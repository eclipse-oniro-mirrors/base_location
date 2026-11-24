/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifdef FEATURE_GNSS_SUPPORT
#include "agnss_ni_manager.h"

#include "call_manager_client.h"
#include "gnss_ability.h"
#include "idevmgr_hdi.h"
#include "iservice_registry.h"
#include "location_data_rdb_manager.h"
#include "location_log.h"
#include "nlohmann/json.hpp"
#ifdef NOTIFICATION_ENABLE
#include "notification_helper.h"
#endif
#include "securec.h"
#include "sms_service_manager_client.h"
#include "string_utils.h"
#include "system_ability_definition.h"
#include "ui_extension_ability_connection.h"
#include "want_agent_helper.h"
#include "want_agent_info.h"
#include "syspara/parameters.h"
#include "common_utils.h"
 
#ifdef NET_MANAGER_ENABLE
#include "net_conn_observer.h"
#include "net_conn_client.h"
#include "net_specifier.h"
#endif
 
#ifdef TEL_CORE_SERVICE_ENABLE
#include "core_service_client.h"
#endif
 
#ifdef TEL_CELLULAR_DATA_ENABLE
#include "cellular_data_client.h"
#endif

namespace OHOS {
namespace Location {
using namespace EventFwk;
constexpr uint32_t MAX_RETRY_TIMES = 3;
constexpr uint32_t TIME_AFTER_EMERGENCY_CALL = 10 * 1000;
constexpr uint32_t NET_REGISTER_TIMEOUT_MS = 8 * 1000;
constexpr int32_t DEFAULT_USERID = 100;
constexpr int32_t INVALID_SUBID = -1;
constexpr short SMS_AGNSS_PORT = 7275;
const std::string SUPL_ES_PDN_SWITCH = "supl_es_pdn_switch";
const std::string CUST_SUPL_SWITCH = "cust_supl_switch";
const std::string URN_APPLICATION_ID = "x-oma-application:ulp.ua";
const std::string AGNSS_NI_SERVICE_NAME = "agnss_ni";
const std::string LOCATION_DIALOG_BUNDLE_NAME = "com.ohos.locationdialog";
const std::string AGNSS_NI_DIALOG_ABILITY_NAME = "ConfirmUIExtAbility";
#ifdef NOTIFICATION_ENABLE
const int32_t GNSS_AGNSS_NI_NOTIFICATION_ID = LOCATION_GNSS_SA_ID * 100;
constexpr uint32_t NOTIFICATION_AUTO_DELETED_TIME = 1000;
#endif

AGnssNiManager* AGnssNiManager::GetInstance()
{
    static AGnssNiManager data;
    return &data;
}

AGnssNiManager::AGnssNiManager()
{
    aGnssNiHandler_ = std::make_shared<AGnssNiHandler>(
        AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT));
}

AGnssNiManager::~AGnssNiManager()
{}

void AGnssNiManager::Run()
{
    LBSLOGI(GNSS, "AGNSS-NI: Run");
    sptr<IGnssInterface> gnssInterface = HDI::Location::Gnss::V2_0::IGnssInterface::Get();
    if (gnssInterface == nullptr) {
        auto gnssAbility = GnssAbility::GetInstance();
        if (!gnssAbility->CheckIfHdiConnected()) {
            gnssAbility->SendConnectHdiEvent();
            gnssInterface = HDI::Location::Gnss::V2_0::IGnssInterface::Get();
        }
    }
}

void AGnssNiManager::AgnssNiSuplInit()
{
#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
    auto gnssAbility = GnssAbility::GetInstance();
    if (gnssAbility != nullptr) {
        gnssAbility->SetAgnssServer();
    }
#endif
}

#ifdef SMS_MMS_ENABLE
static bool IsFromDefaultSubId(const OHOS::EventFwk::Want &want)
{
    int32_t subId = want.GetIntParam("slotId", INVALID_SUBID);
    int32_t defaultId = Singleton<Telephony::SmsServiceManagerClient>::GetInstance().GetDefaultSmsSlotId();
    LBSLOGD(GNSS, "current subId %{public}d, defaultSubId %{public}d", subId, defaultId);
    if (subId != INVALID_SUBID && subId != defaultId) {
        return false;
    }
    return true;
}
#endif

void AGnssNiManager::CheckWapSuplInit(const EventFwk::Want &want)
{
#ifdef SMS_MMS_ENABLE
    AgnssNiSuplInit();
    if (!IsFromDefaultSubId(want)) {
        LBSLOGE(GNSS, "supl init message does not come from default sub");
        return;
    }

    std::string applicationId = want.GetStringParam("applicationId");
    /*
     * The WAP application id SHALL be as registered with OMNA (URN: x-oma-application:ulp.ua)
     * and the assigned code value is (0x10).
     */
    if (!(applicationId == "16" || applicationId == URN_APPLICATION_ID)) {
        LBSLOGE(GNSS, "supl init message application Id %{public}s", applicationId.c_str());
        return;
    }

    std::string rawData = want.GetStringParam("rawData");
    sptr<IGnssInterface> gnssInterface = HDI::Location::Gnss::V2_0::IGnssInterface::Get();
    if (gnssInterface == nullptr) {
        LBSLOGE(GNSS, "gnssInterfacev1_0 is nullptr");
        return;
    }
    gnssInterface->SendNetworkInitiatedMsg(rawData, rawData.length());
#endif
}

void AGnssNiManager::CheckSmsSuplInit(const EventFwk::Want &want)
{
#ifdef SMS_MMS_ENABLE
    short smsPort = want.GetShortParam("port", 0);
    if (smsPort != SMS_AGNSS_PORT) {
        LBSLOGI(GNSS, "sms port = %{public}u", smsPort);
        return;
    }
    AgnssNiSuplInit();
    if (!IsFromDefaultSubId(want)) {
        LBSLOGE(GNSS, "supl init message does not come from default sub");
        return;
    }

    std::vector<std::string> pdus = want.GetStringArrayParam(std::string("pdus"));
    if (pdus.empty()) {
        LBSLOGI(GNSS, "pdus is null");
        return;
    }
    bool isCdma = want.GetBoolParam("isCdma", false);
    std::vector<unsigned char> pdu = StringUtils::HexToByteVector(pdus[0]);
    auto message = new Telephony::ShortMessage();
    std::u16string netType = isCdma ? u"3gpp2" : u"3gpp";
    Telephony::ShortMessage::CreateMessage(pdu, netType, *message);

    if (message != nullptr) {
        std::string rawUserData = StringUtils::StringToHex(message->GetRawUserData());
        sptr<IGnssInterface> gnssInterface = HDI::Location::Gnss::V2_0::IGnssInterface::Get();
        if (gnssInterface == nullptr) {
            LBSLOGE(GNSS, "gnssInterfacev1_0 is nullptr");
            delete message;
            message = nullptr;
            return;
        }
        gnssInterface->SendNetworkInitiatedMsg(rawUserData, rawUserData.length());
        delete message;
        message = nullptr;
    }
#endif
}

// LCOV_EXCL_START
#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
void AGnssNiManager::OnRequestSuplDns(std::string fqdn)
{
    if (QuerySuplEsPdnSwitch()) {
        CheckIfNeedEmergencyApn(fqdn);
        if (aGnssNiHandler_ == nullptr) {
            return;
        }
        auto task = [=]() {
            HandleRequestSuplConnectionEs(fqdn);
        };
        aGnssNiHandler_->PostTask(task);
    }
}
 
bool AGnssNiManager::QuerySuplEsPdnSwitch()
{
    bool suplEsPdnSwitchState = system::GetBoolParameter(SUPL_ES_PDN_SWITCH, false);
    return suplEsPdnSwitchState;
}
 
bool AGnssNiManager::QueryCustSuplSwitch()
{
    bool suplEsPdnSwitchState = system::GetBoolParameter(CUST_SUPL_SWITCH, false);
    return suplEsPdnSwitchState;
}
 
void AGnssNiManager::CheckIfNeedEmergencyApn(std::string serverName)
{
    if (CommonUtils::StartWith(serverName, "e-slp.")) {
        needEmergencyApn_ = true;
        return;
    }
    needEmergencyApn_ = false;
}
 
void AGnssNiManager::HandleRequestSuplConnectionEs(std::string host)
{
#ifdef NET_MANAGER_ENABLE
    NetManagerStandard::NetSpecifier netSpecifier;
    NetManagerStandard::NetAllCapabilities netAllCapabilities;
    netAllCapabilities.bearerTypes_.insert(NetManagerStandard::NetBearType::BEARER_CELLULAR);
    if (needEmergencyApn_) {
        return;
    } else {
        netAllCapabilities.netCaps_.insert(NetManagerStandard::NetCap::NET_CAPABILITY_SUPL);
    }
    sptr<NetManagerStandard::NetSpecifier> specifier =
        new NetManagerStandard::NetSpecifier(netSpecifier);
    aGnssNiNetworkcallbackEs_ = new AGnssNiNetworkCallbackEs();
    aGnssNiNetworkcallbackEs_->host_ = host;
    int32_t result = NetManagerStandard::NetConnClient::GetInstance().RegisterNetConnCallback(
        specifier, aGnssNiNetworkcallbackEs_, NET_REGISTER_TIMEOUT_MS);
    if (result != 0) {
        NetManagerStandard::NetConnClient::GetInstance().UnregisterNetConnCallback(aGnssNiNetworkcallbackEs_);
        aGnssNiNetworkcallbackEs_ = nullptr;
    }
#endif
}
 
void AGnssNiManager::ReleaseDataConnection(int agpsDataConnStatus)
{
    if (aGpsDataConnectionState_ == AGPS_STATUS::AGPS_DATA_CONNECTION_CLOSED) {
        return;
    }
    aGpsDataConnectionState_ = AGPS_STATUS::AGPS_DATA_CONNECTION_CLOSED;
    if (isSuplEsConnected_) {
        int32_t result = NetManagerStandard::NetConnClient::GetInstance().UnregisterNetConnCallback(
            aGnssNiNetworkcallbackEs_);
        isSuplEsConnected_ = false;
        aGnssNiNetworkcallbackEs_ = nullptr;
    }
    NetworkState networkState;
    networkState.state = HDI::Location::Agnss::V2_0::DATA_CONNECTION_DISCONNECTED;
    sptr<IAGnssInterface> agnssInterface = IAGnssInterface::Get();
    if (agnssInterface == nullptr) {
        LBSLOGE(GNSS, "agnssInterface is nullptr");
        return;
    }
    switch (agpsDataConnStatus) {
        case GPS_AGPS_DATA_CONN_FAILED:
            agnssInterface->SendNetworkState(networkState);
            break;
        case GPS_RELEASE_AGPS_DATA_CONN:
            agnssInterface->SendNetworkState(networkState);
            break;
    }
}
#endif
// LCOV_EXCL_STOP

bool AGnssNiManager::IsInEmergency()
{
    std::unique_lock<std::mutex> lock(callStateMutex_);
    bool isInEmergencyExtension = (emergencyCallEndTime_ > 0) &&
        ((CommonUtils::GetCurrentTime() - emergencyCallEndTime_) < TIME_AFTER_EMERGENCY_CALL);

    return isInEmergencyCall_ || isInEmergencyExtension;
}

void AGnssNiManager::OnCallStateChanged(const EventFwk::Want &want)
{
#ifdef CALL_MANAGER_ENABLE
    int32_t state = want.GetIntParam("state", (int32_t)Telephony::TelCallState::CALL_STATUS_UNKNOWN);
    if (state == (int32_t)Telephony::TelCallState::CALL_STATUS_DIALING) {
        int32_t slotId = want.GetIntParam("slotId", -1);
        std::string phoneNumber = want.GetStringParam("number");
        auto tmpPhoneNumber = Str8ToStr16(phoneNumber);
        std::unique_lock<std::mutex> lock(callStateMutex_);
        auto clientPtr = DelayedSingleton<Telephony::CallManagerClient>::GetInstance();
        clientPtr->Init(OHOS::TELEPHONY_CALL_MANAGER_SYS_ABILITY_ID);
        clientPtr->IsEmergencyPhoneNumber(tmpPhoneNumber, slotId, isInEmergencyCall_);
        if (isInEmergencyCall_) {
            emergencyCallEndTime_ = CommonUtils::GetCurrentTime();
            isInEmergencyCall_ = false;
        }
    }
    return;
#endif
}

// LCOV_EXCL_START
std::string AGnssNiManager::BuildStartCommand(const GnssNiNotificationRequest &notif)
{
    nlohmann::json param;
    std::string uiType = "sysDialog/common";
    param["ability.want.params.uiExtensionType"] = uiType;
    std::string message = DecodeNiString(notif.supplicantInfo, notif.supplicantInfoEncoding) +
        DecodeNiString(notif.notificationText, notif.notificationTextEncoding);
    param["message"] = message;
    std::string cmdData = param.dump();
    return cmdData;
}

static void ConnectExtensionAbility(const AAFwk::Want &want, const std::string &commandStr)
{
    std::string bundleName = LOCATION_DIALOG_BUNDLE_NAME;
    std::string abilityName = AGNSS_NI_DIALOG_ABILITY_NAME;
    sptr<UIExtensionAbilityConnection> connection(
        new (std::nothrow) UIExtensionAbilityConnection(commandStr, bundleName, abilityName));
    if (connection == nullptr) {
        LBSLOGE(GNSS, "connect UIExtensionAbilityConnection fail");
        return;
    }

    std::string identity = IPCSkeleton::ResetCallingIdentity();
    auto ret =
        AAFwk::ExtensionManagerClient::GetInstance().ConnectServiceExtensionAbility(want, connection, nullptr, -1);
    LBSLOGI(GNSS, "connect service extension ability result = %{public}d", ret);
    IPCSkeleton::SetCallingIdentity(identity);
    return;
}

void AGnssNiManager::OpenNiDialog(const GnssNiNotificationRequest &notif)
{
    LBSLOGI(GNSS, "ConnectExtension");
    AAFwk::Want want;
    std::string bundleName = "com.ohos.sceneboard";
    std::string abilityName = "com.ohos.sceneboard.systemdialog";
    want.SetElementName(bundleName, abilityName);
    std::string connectStr = BuildStartCommand(notif);
    ConnectExtensionAbility(want, connectStr);
}

std::string AGnssNiManager::DecodeNiString(std::string original, int coding)
{
    if (coding == GNSS_NI_ENCODING_FORMAT_NULL) {
        return original;
    }

    std::string tmp = StringUtils::HexToString(original);
    switch (coding) {
        case GNSS_NI_ENCODING_FORMAT_SUPL_GSM_DEFAULT: {
            return StringUtils::Gsm7Decode(tmp);
        }
        case GNSS_NI_ENCODING_FORMAT_SUPL_UCS2: {
            std::wstring decodedUCS2String = StringUtils::Ucs2ToWstring(tmp);
            return StringUtils::WstringToString(decodedUCS2String);
        }
        case GNSS_NI_ENCODING_FORMAT_SUPL_UTF8: {
            std::wstring decodedUTF8String = StringUtils::Utf8ToWstring(tmp);
            return StringUtils::WstringToString(decodedUTF8String);
        }
        default: {
            LBSLOGE(GNSS, "unknow encoding %{public}d for NI text %{public}s", coding, original.c_str());
            return original;
        }
    }
}

void AGnssNiManager::SendNiNotification(const GnssNiNotificationRequest &notif)
{
#ifdef NOTIFICATION_ENABLE
    std::shared_ptr<Notification::NotificationNormalContent> notificationNormalContent =
        std::make_shared<Notification::NotificationNormalContent>();
    if (notificationNormalContent == nullptr) {
        LBSLOGE(GNSS, "get notification normal content nullptr");
        return;
    }
    std::string title = "Location Request";
    std::string msgBody = DecodeNiString(notif.supplicantInfo, notif.supplicantInfoEncoding) +
        DecodeNiString(notif.notificationText, notif.notificationTextEncoding);
    if (msgBody.empty()) {
        msgBody = "SUPL Service";
    }
    std::string message = "Requested by " + msgBody;
    notificationNormalContent->SetTitle(title);
    notificationNormalContent->SetText(message);
    std::shared_ptr<OHOS::Notification::NotificationContent> notificationContent =
        std::make_shared<OHOS::Notification::NotificationContent>(notificationNormalContent);
    if (notificationContent == nullptr) {
        LBSLOGE(GNSS, "get notification content nullptr");
        return;
    }
    Notification::NotificationRequest request;
    request.SetNotificationId(GNSS_AGNSS_NI_NOTIFICATION_ID);
    request.SetContent(notificationContent);
    request.SetCreatorUid(LOCATOR_UID);
    request.SetCreatorPid(getpid());
    request.SetAutoDeletedTime(NOTIFICATION_AUTO_DELETED_TIME);
    request.SetTapDismissed(true);
    request.SetSlotType(Notification::NotificationConstant::SlotType::SOCIAL_COMMUNICATION);
    int32_t userId = DEFAULT_USERID;
    if (!CommonUtils::GetCurrentUserId(userId)) {
        userId = DEFAULT_USERID;
    }
    request.SetCreatorUserId(userId);
    int32_t ret = Notification::NotificationHelper::PublishNotification(request);
    if (ret != 0) {
        LBSLOGE(GNSS, "Publish Notification errorCode = %{public}d", ret);
        return;
    }
    LBSLOGI(GNSS, "GNSS service publish notification success");
#else
    LBSLOGI(GNSS, "GNSS service publish notification not support");
#endif
}
// LCOV_EXCL_STOP

void AGnssNiManager::SendUserResponse(GnssNiResponseCmd responseCmd)
{
    sptr<IGnssInterface> gnssInterface = HDI::Location::Gnss::V2_0::IGnssInterface::Get();
    if (gnssInterface == nullptr) {
        LBSLOGE(GNSS, "gnssInterfacev1_0 is nullptr");
        return;
    }
    gnssInterface->SendNiUserResponse(niNotificationId_.load(), responseCmd);
}

void AGnssNiManager::HandleNiNotification(const GnssNiNotificationRequest &notif)
{
    niNotificationId_.store(notif.gnssNiNotificationId);
    bool needNotify = (notif.notificationCategory & GNSS_NI_NOTIFICATION_REQUIRE_NOTIFY) != 0;
    bool needVerify = (notif.notificationCategory & GNSS_NI_NOTIFICATION_REQUIRE_VERIFY) != 0;
    bool privacyOverride = (notif.notificationCategory & GNSS_NI_NOTIFICATION_REQUIRE_PRIVACY_OVERRIDE) != 0;
    if (LocationDataRdbManager::QuerySystemSwitchState() != ENABLED && !IsInEmergency()) {
        SendUserResponse(GNSS_NI_RESPONSE_CMD_NO_RESPONSE);
    }

    if (needNotify) {
        if (needVerify) {
            OpenNiDialog(notif);
        } else {
            SendNiNotification(notif);
            SendUserResponse(GNSS_NI_RESPONSE_CMD_ACCEPT);
        }
    }

    if (!needNotify || privacyOverride) {
        SendUserResponse(GNSS_NI_RESPONSE_CMD_ACCEPT);
    }
}

AGnssNiHandler::AGnssNiHandler(const std::shared_ptr<AppExecFwk::EventRunner> &runner)
    : EventHandler(runner)
{}
 
AGnssNiHandler::~AGnssNiHandler()
{}
 
#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
#ifdef NET_MANAGER_ENABLE
int32_t AGnssNiNetworkCallbackEs::NetConnectionPropertiesChange(
    sptr<NetManagerStandard::NetHandle> &netHandle, const sptr<NetManagerStandard::NetLinkInfo> &info)
{
    if (info == nullptr) {
        return -1;
    }
    std::list<OHOS::NetManagerStandard::INetAddr> netAddrList = info->netAddrList_;
    if (netAddrList.size() < 1) {
        return -1;
    }
    std::string address = netAddrList.front().address_;
    auto gnssAbility = GnssAbility::GetInstance();
    if (gnssAbility == nullptr) {
        return -1;
    }
    auto agnssAbility = AGnssNiManager::GetInstance();
    if (address != "") {
        if (agnssAbility->QueryCustSuplSwitch()) {
            return 0;
        } else {
            gnssAbility->SetSuplDnsResult(address);
        }
        agnssAbility->isSuplEsConnected_ = true;
    }
    return 0;
}
 
int32_t AGnssNiNetworkCallbackEs::NetLost(sptr<NetManagerStandard::NetHandle> &netHandle)
{
    auto agnssNiManager = AGnssNiManager::GetInstance();
    if (agnssNiManager == nullptr) {
        LBSLOGE(GNSS, "RequestSuplDns: gnss ability is nullptr");
        return ERR_OK;
    }
    agnssNiManager->ReleaseDataConnection(GPS_AGPS_DATA_CONN_FAILED);
    return ERR_OK;
}
 
int32_t AGnssNiNetworkCallbackEs::NetUnavailable()
{
    auto agnssNiManager = AGnssNiManager::GetInstance();
    if (agnssNiManager == nullptr) {
        LBSLOGE(GNSS, "RequestSuplDns: gnss ability is nullptr");
        return ERR_OK;
    }
    agnssNiManager->ReleaseDataConnection(GPS_AGPS_DATA_CONN_FAILED);
    return ERR_OK;
}
#endif
#endif
}  // namespace Location
}  // namespace OHOS
#endif
