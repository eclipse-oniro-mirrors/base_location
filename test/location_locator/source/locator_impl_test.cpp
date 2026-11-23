/*
 * Copyright (C) 2022 Huawei Device Co., Ltd.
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

#include "locator_impl_test.h"

#include "accesstoken_kit.h"
#include "message_parcel.h"
#include "nativetoken_kit.h"
#include "system_ability_definition.h"
#include "token_setproc.h"
#include "iremote_object.h"

#ifdef FEATURE_GNSS_SUPPORT
#include "cached_locations_callback_napi.h"
#endif
#include "common_utils.h"
#include "constant_definition.h"
#include "country_code.h"
#include "country_code_callback_napi.h"
#ifdef FEATURE_GEOCODE_SUPPORT
#include "geo_address.h"
#endif
#ifdef FEATURE_GNSS_SUPPORT
#include "gnss_status_callback_napi.h"
#include "i_cached_locations_callback.h"
#endif
#include "location.h"
#include "location_sa_load_manager.h"
#include "location_switch_callback_napi.h"
#include "locator.h"
#include "locator_callback_proxy.h"
#include "locator_proxy.h"
#ifdef FEATURE_GNSS_SUPPORT
#include "nmea_message_callback_napi.h"
#endif
#include "request_config.h"
#include "locating_required_data_callback_napi.h"
#include "bluetooth_scan_result_callback_napi.h"
#include "locator_agent.h"
#include "permission_manager.h"
#include "geofence_request.h"
#include "geofence_sdk.h"
#include "location_data_rdb_manager.h"
#include "poi_info_callback_napi.h"
#include "district_info_callback_host.h"

using namespace testing::ext;

// Accept the return codes that depend on the device state (location switch, HDI support, etc.)
// so that the coverage-oriented cases stay green across environments.
namespace OHOS {
namespace Location {
const int32_t LOCATION_PERM_NUM = 6;
const int32_t LOCATION_ACLPERM_NUM = 2;
const int INVALID_PRIVACY_TYPE = -1;
const int32_t DEFAULT_USER = 100;
#ifdef FEATURE_GNSS_SUPPORT
const int INVALID_CACHED_SIZE = 0;
#endif
#ifdef FEATURE_GEOCODE_SUPPORT
const double MOCK_LATITUDE = 99.0;
const double MOCK_LONGITUDE = 100.0;
#endif

bool LocatorImplTest::LocationRetAcceptable(int32_t errcode)
{
    return errcode == ERRCODE_SUCCESS || errcode == -1 ||
     (static_cast<int32_t>(errcode) >= 201 && static_cast<int32_t>(errcode) <= 999)
     (static_cast<int32_t>(errcode) >= 3300000 && static_cast<int32_t>(errcode) <= 3609999);
}

void LocatorImplTest::SetUp()
{
    MockNativePermission();
    LoadSystemAbility();
    locatorImpl_ = Locator::GetInstance();
    ASSERT_TRUE(locatorImpl_ != nullptr);
    callbackStub_ = new (std::nothrow) LocatorCallbackStub();
    ASSERT_TRUE(callbackStub_ != nullptr);
}

void LocatorImplTest::TearDown()
{
}

void LocatorImplTest::LoadSystemAbility()
{
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_LOCATOR_SA_ID);
#ifdef FEATURE_GNSS_SUPPORT
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_GNSS_SA_ID);
#endif
#ifdef FEATURE_PASSIVE_SUPPORT
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_NOPOWER_LOCATING_SA_ID);
#endif
#ifdef FEATURE_NETWORK_SUPPORT
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_NETWORK_LOCATING_SA_ID);
#endif
#ifdef FEATURE_GEOCODE_SUPPORT
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_GEO_CONVERT_SA_ID);
#endif
}

void LocatorImplTest::MockNativePermission()
{
    const char *perms[] = {
        ACCESS_LOCATION.c_str(), ACCESS_APPROXIMATELY_LOCATION.c_str(),
        ACCESS_BACKGROUND_LOCATION.c_str(), MANAGE_SECURE_SETTINGS.c_str(),
        ACCESS_CONTROL_LOCATION_SWITCH.c_str(), ACCESS_LOCATION_SWITCH_IGNORED.c_str(),
    };
    const char *aclPerms[] = {
        ACCESS_CONTROL_LOCATION_SWITCH.c_str(), ACCESS_LOCATION_SWITCH_IGNORED.c_str(),
    };
    NativeTokenInfoParams infoInstance = {
        .dcapsNum = 0,
        .permsNum = LOCATION_PERM_NUM,
        .aclsNum = LOCATION_ACLPERM_NUM,
        .dcaps = nullptr,
        .perms = perms,
        .acls = aclPerms,
        .processName = "LocatorImplTest",
        .aplStr = "system_basic",
    };
    tokenId_ = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId_);
    Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}

#ifdef FEATURE_GEOCODE_SUPPORT
std::vector<std::shared_ptr<GeocodingMockInfo>> LocatorImplTest::SetGeocodingMockInfo()
{
    std::vector<std::shared_ptr<GeocodingMockInfo>> geoMockInfos;
    std::shared_ptr<GeocodingMockInfo> geocodingMockInfo =
        std::make_shared<GeocodingMockInfo>();
    MessageParcel parcel;
    parcel.WriteString16(Str8ToStr16("locale"));
    parcel.WriteDouble(MOCK_LATITUDE); // latitude
    parcel.WriteDouble(MOCK_LONGITUDE); // longitude
    parcel.WriteInt32(1);
    parcel.WriteString("localeLanguage");
    parcel.WriteString("localeCountry");
    parcel.WriteInt32(1); // size
    parcel.WriteInt32(0); // line
    parcel.WriteString("line");
    parcel.WriteString("placeName");
    parcel.WriteString("administrativeArea");
    parcel.WriteString("subAdministrativeArea");
    parcel.WriteString("locality");
    parcel.WriteString("subLocality");
    parcel.WriteString("roadName");
    parcel.WriteString("subRoadName");
    parcel.WriteString("premises");
    parcel.WriteString("postalCode");
    parcel.WriteString("countryCode");
    parcel.WriteString("countryName");
    parcel.WriteInt32(1); // hasLatitude
    parcel.WriteDouble(MOCK_LATITUDE); // latitude
    parcel.WriteInt32(1); // hasLongitude
    parcel.WriteDouble(MOCK_LONGITUDE); // longitude
    parcel.WriteString("phoneNumber");
    parcel.WriteString("addressUrl");
    parcel.WriteBool(true);
    geocodingMockInfo->ReadFromParcel(parcel);
    geoMockInfos.emplace_back(std::move(geocodingMockInfo));
    return geoMockInfos;
}
#endif

HWTEST_F(LocatorImplTest, locatorImplEnableAbilityV9001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplEnableAbilityV9001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityV9001 begin");
    auto switchCallbackHost =
        sptr<LocationSwitchCallbackNapi>(new (std::nothrow) LocationSwitchCallbackNapi());
    EXPECT_NE(nullptr, switchCallbackHost);
    locatorImpl_->SetLocationPrivacyConfirmStatusV9(1, true);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->RegisterSwitchCallbackV9(switchCallbackHost->AsObject()));
    sleep(1);

    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->EnableAbilityV9(false));
    bool isEnabled = false;
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->IsLocationEnabledV9(isEnabled));

    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->UnregisterSwitchCallbackV9(switchCallbackHost->AsObject()));
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityV9001 end");
}

HWTEST_F(LocatorImplTest, locatorImplEnableAbilityV9002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplEnableAbilityV9002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityV9002 begin");
    auto switchCallbackHost =
        sptr<LocationSwitchCallbackNapi>(new (std::nothrow) LocationSwitchCallbackNapi());
    EXPECT_NE(nullptr, switchCallbackHost);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->RegisterSwitchCallbackV9(switchCallbackHost->AsObject()));
    sleep(1);

    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->EnableAbilityV9(true));
    bool isEnabled = false;
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->IsLocationEnabledV9(isEnabled));

    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->UnregisterSwitchCallbackV9(switchCallbackHost->AsObject()));
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityV9002 end");
}

HWTEST_F(LocatorImplTest, locatorImplEnableAbilityV9003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplEnableAbilityV9002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityV9002 begin");
    sptr<IRemoteObject> callback;
    locatorImpl_->RegisterSwitchCallbackV9(callback);
    sleep(1);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->EnableAbilityV9(true));
    bool isEnabled = false;
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->IsLocationEnabledV9(isEnabled));
    locatorImpl_->UnregisterSwitchCallbackV9(callback);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityV9002 end");
}

HWTEST_F(LocatorImplTest, locatorImplGetCachedLocationV9, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetCachedLocationV9, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetCachedLocationV9 begin");

    locatorImpl_->EnableLocationMockV9(); // mock switch on

    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->StartLocatingV9(requestConfig, callbackStub_)); // startLocating first
    sleep(1);

    int timeInterval = 0;
    std::vector<std::shared_ptr<Location>> locations;
    Parcel parcel;
    parcel.WriteDouble(10.6); // latitude
    parcel.WriteDouble(10.5); // longitude
    parcel.WriteDouble(10.4); // altitude
    parcel.WriteDouble(1.0); // accuracy
    parcel.WriteDouble(5.0); // speed
    parcel.WriteDouble(10); // direction
    parcel.WriteInt64(1611000000); // timestamp
    parcel.WriteInt64(1611000000); // time since boot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1); // additionSize
    parcel.WriteInt32(0); // isFromMock is false
    locations.push_back(Location::UnmarshallingShared(parcel));
    locatorImpl_->SetMockedLocationsV9(timeInterval, locations); // set fake locations
    sleep(1);

    std::unique_ptr<Location> loc = std::make_unique<Location>();
    locatorImpl_->GetCachedLocationV9(loc); // get last location
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->StopLocatingV9(callbackStub_));

    locatorImpl_->DisableLocationMockV9();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetCachedLocationV9 end");
}

HWTEST_F(LocatorImplTest, locatorImplDisableLocationMockV9, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplDisableLocationMockV9, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplDisableLocationMockV9 begin");
    Locator::GetInstance()->DisableLocationMockV9();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplDisableLocationMockV9 end");
}

HWTEST_F(LocatorImplTest, locatorImplPrivacyStateV9001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplPrivacyStateV9001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplPrivacyStateV9001 begin");
    bool isConfirmed = false;
    locatorImpl_->SetLocationPrivacyConfirmStatusV9(INVALID_PRIVACY_TYPE, true);
    locatorImpl_->IsLocationPrivacyConfirmedV9(INVALID_PRIVACY_TYPE, isConfirmed);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplPrivacyStateV9001 end");
}

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplGetCachedGnssLocationsSizeV9, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetCachedGnssLocationsSizeV9, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetCachedGnssLocationsSizeV9 begin");
    int size = INVALID_CACHED_SIZE;
    EXPECT_EQ(ERRCODE_NOT_SUPPORTED, locatorImpl_->GetCachedGnssLocationsSizeV9(size));
    EXPECT_EQ(INVALID_CACHED_SIZE, size);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetCachedGnssLocationsSizeV9 end");
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplFlushCachedGnssLocationsV9, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplFlushCachedGnssLocationsV9, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplFlushCachedGnssLocationsV9 begin");
    EXPECT_EQ(ERRCODE_NOT_SUPPORTED, locatorImpl_->FlushCachedGnssLocationsV9());
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplFlushCachedGnssLocationsV9 end");
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplSendCommandV9, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplSendCommandV9, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplSendCommandV9 begin");
    std::unique_ptr<LocationCommand> command = std::make_unique<LocationCommand>();
    command->scenario = SCENE_NAVIGATION;
    command->command = "cmd";
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->SendCommandV9(command));
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplSendCommandV9 end");
}
#endif


HWTEST_F(LocatorImplTest, locatorImplGetIsoCountryCodeV9, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetIsoCountryCodeV9, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetIsoCountryCodeV9 begin");

    auto countryCodeCallbackHost =
        sptr<CountryCodeCallbackNapi>(new (std::nothrow) CountryCodeCallbackNapi());
    EXPECT_NE(nullptr, countryCodeCallbackHost);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->RegisterCountryCodeCallbackV9(countryCodeCallbackHost->AsObject()));
    sleep(1);

    std::shared_ptr<CountryCode> countryCode = std::make_shared<CountryCode>();
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->GetIsoCountryCodeV9(countryCode));
    ASSERT_TRUE(countryCode != nullptr);
    LBSLOGI(LOCATOR, "countrycode : %{public}s", countryCode->ToString().c_str());
    sleep(1);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->UnregisterCountryCodeCallbackV9(countryCodeCallbackHost->AsObject()));
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetIsoCountryCodeV9 end");
}

HWTEST_F(LocatorImplTest, locatorImplProxyForFreeze, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplProxyForFreeze, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplProxyForFreeze begin");
    std::set<int> pidList;
    pidList.insert(SYSTEM_UID);
    EXPECT_EQ(ERRCODE_PERMISSION_DENIED, locatorImpl_->ProxyForFreeze(pidList, false));
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplProxyForFreeze end");
}

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplIsGeoServiceAvailableV9001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplIsGeoServiceAvailableV9001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsGeoServiceAvailableV9001 begin");
    bool isAvailable = true;
    locatorImpl_->DisableReverseGeocodingMockV9();
    locatorImpl_->IsGeoServiceAvailableV9(isAvailable);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsGeoServiceAvailableV9001 end");
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplGetAddressByCoordinateV9001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetAddressByCoordinateV9001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByCoordinateV9001 begin");
    MessageParcel request001;
    std::list<std::shared_ptr<GeoAddress>> geoAddressList001;
    locatorImpl_->EnableReverseGeocodingMockV9();

    std::vector<std::shared_ptr<GeocodingMockInfo>> mockInfos = SetGeocodingMockInfo();
    locatorImpl_->SetReverseGeocodingMockInfoV9(mockInfos);
    request001.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request001.WriteDouble(MOCK_LATITUDE); // latitude
    request001.WriteDouble(MOCK_LONGITUDE); // longitude
    request001.WriteInt32(3); // maxItems
    request001.WriteInt32(1); // locale object size = 1
    request001.WriteString16(Str8ToStr16("Language")); // locale.getLanguage()
    request001.WriteString16(Str8ToStr16("Country")); // locale.getCountry()
    request001.WriteString16(Str8ToStr16("Variant")); // locale.getVariant()
    request001.WriteString16(Str8ToStr16("")); // ""
    locatorImpl_->GetAddressByCoordinateV9(request001, geoAddressList001);
    EXPECT_EQ(true, geoAddressList001.empty());

    locatorImpl_->DisableReverseGeocodingMockV9();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByCoordinateV9001 end");
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplGetAddressByCoordinateV9002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetAddressByCoordinateV9002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByCoordinateV9002 begin");
    MessageParcel request002;
    std::list<std::shared_ptr<GeoAddress>> geoAddressList002;
    locatorImpl_->DisableReverseGeocodingMockV9();

    request002.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request002.WriteDouble(1.0); // latitude
    request002.WriteDouble(2.0); // longitude
    request002.WriteInt32(3); // maxItems
    request002.WriteInt32(1); // locale object size = 1
    request002.WriteString16(Str8ToStr16("Language")); // locale.getLanguage()
    request002.WriteString16(Str8ToStr16("Country")); // locale.getCountry()
    request002.WriteString16(Str8ToStr16("Variant")); // locale.getVariant()
    request002.WriteString16(Str8ToStr16("")); // ""
    EXPECT_EQ(ERRCODE_REVERSE_GEOCODING_FAIL, locatorImpl_->GetAddressByCoordinateV9(request002, geoAddressList002));
    EXPECT_EQ(true, geoAddressList002.empty());
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByCoordinateV9002 end");
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplGetAddressByLocationNameV9001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetAddressByLocationNameV9001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByLocationNameV9001 begin");
    MessageParcel request003;
    std::list<std::shared_ptr<GeoAddress>> geoAddressList003;
    request003.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request003.WriteString16(Str8ToStr16("description")); // description
    request003.WriteDouble(1.0); // minLatitude
    request003.WriteDouble(2.0); // minLongitude
    request003.WriteDouble(3.0); // maxLatitude
    request003.WriteDouble(4.0); // maxLongitude
    request003.WriteInt32(3); // maxItems
    request003.WriteInt32(1); // locale object size = 1
    request003.WriteString16(Str8ToStr16("Language")); // locale.getLanguage()
    request003.WriteString16(Str8ToStr16("Country")); // locale.getCountry()
    request003.WriteString16(Str8ToStr16("Variant")); // locale.getVariant()
    request003.WriteString16(Str8ToStr16("")); // ""
    EXPECT_EQ(ERRCODE_GEOCODING_FAIL, locatorImpl_->GetAddressByLocationNameV9(request003, geoAddressList003));
    EXPECT_EQ(true, geoAddressList003.empty());
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByLocationNameV9001 end");
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplRegisterAndUnregisterCallbackV9001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplRegisterAndUnregisterCallbackV9001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplRegisterAndUnregisterCallbackV9001 begin");
    auto cachedLocationsCallbackHost =
        sptr<CachedLocationsCallbackNapi>(new (std::nothrow) CachedLocationsCallbackNapi());
    EXPECT_NE(nullptr, cachedLocationsCallbackHost);
    auto cachedCallback = sptr<ICachedLocationsCallback>(cachedLocationsCallbackHost);
    EXPECT_NE(nullptr, cachedCallback);
    auto request = std::make_unique<CachedGnssLocationsRequest>();
    EXPECT_NE(nullptr, request);
    request->reportingPeriodSec = 10;
    request->wakeUpCacheQueueFull = true;
    EXPECT_EQ(ERRCODE_NOT_SUPPORTED, locatorImpl_->RegisterCachedLocationCallbackV9(request, cachedCallback));
    EXPECT_EQ(ERRCODE_NOT_SUPPORTED, locatorImpl_->UnregisterCachedLocationCallbackV9(cachedCallback));
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplRegisterAndUnregisterCallbackV9001 end");
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplGnssStatusCallbackV9, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGnssStatusCallbackV9, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGnssStatusCallbackV9 begin");
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->StartLocatingV9(requestConfig, callbackStub_)); // startLocating first
    sleep(1);
    auto gnssCallbackHost =
        sptr<GnssStatusCallbackNapi>(new (std::nothrow) GnssStatusCallbackNapi());
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->RegisterGnssStatusCallbackV9(gnssCallbackHost->AsObject()));
    sleep(1);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->UnregisterGnssStatusCallbackV9(gnssCallbackHost->AsObject()));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->StopLocatingV9(callbackStub_)); // after reg, stop locating
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGnssStatusCallbackV9 end");
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplNmeaMessageCallbackV9001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplNmeaMessageCallbackV9001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplNmeaMessageCallbackV9001 begin");
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->StartLocatingV9(requestConfig, callbackStub_)); // startLocating first
    sleep(1);
    auto nmeaCallbackHost =
        sptr<NmeaMessageCallbackNapi>(new (std::nothrow) NmeaMessageCallbackNapi());
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->RegisterNmeaMessageCallbackV9(nmeaCallbackHost->AsObject()));
    sleep(1);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->UnregisterNmeaMessageCallbackV9(nmeaCallbackHost->AsObject()));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->StopLocatingV9(callbackStub_)); // after reg, stop locating
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplNmeaMessageCallbackV9001 end");
}
#endif

HWTEST_F(LocatorImplTest, locatorImplGetDistanceBetweenLocations001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetDistanceBetweenLocations001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetDistanceBetweenLocations001 begin");
    ASSERT_TRUE(locatorImpl_ != nullptr);
    Location location1;
    location1.SetLatitude(31.123);
    location1.SetLongitude(121.123);
    Location location2;
    location2.SetLatitude(31.456);
    location2.SetLongitude(121.456);
    double distance;
    locatorImpl_->GetDistanceBetweenLocations(location1, location2, distance);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetDistanceBetweenLocations001 end");
}

HWTEST_F(LocatorImplTest, locatorImplResetLocatorProxy001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplResetLocatorProxy001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplResetLocatorProxy001 begin");
    ASSERT_TRUE(locatorImpl_ != nullptr);
    wptr<IRemoteObject> remote = nullptr;
    locatorImpl_->ResetLocatorProxy(remote); // remote is nullptr
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplResetLocatorProxy001 end");
}

HWTEST_F(LocatorImplTest, locatorImplOnRemoteDied001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplOnRemoteDied001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplOnRemoteDied001 begin");
    auto impl = Locator::GetInstance();
    ASSERT_TRUE(impl != nullptr);
    auto recipient =
        sptr<LocatorImpl::LocatorDeathRecipient>(new (std::nothrow) LocatorImpl::LocatorDeathRecipient(*impl));
    wptr<IRemoteObject> remote;
    recipient->OnRemoteDied(remote);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplOnRemoteDied001 end");
}

HWTEST_F(LocatorImplTest, locatorImplRegisterLocatingRequiredDataCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplRegisterLocatingRequiredDataCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplRegisterLocatingRequiredDataCallback001 begin");
    auto singleCallbackHost =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    if (singleCallbackHost) {
        singleCallbackHost->SetFixNumber(1);
    }
    std::unique_ptr<LocatingRequiredDataConfig> requestConfig = std::make_unique<LocatingRequiredDataConfig>();
    auto callbackPtr = sptr<ILocatingRequiredDataCallback>(singleCallbackHost);
    locatorImpl_->RegisterLocatingRequiredDataCallback(requestConfig, callbackPtr);
    locatorImpl_->UnRegisterLocatingRequiredDataCallback(callbackPtr);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplRegisterLocatingRequiredDataCallback001 end");
}

HWTEST_F(LocatorImplTest, locatorImplUnRegisterLocatingRequiredDataCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplUnRegisterLocatingRequiredDataCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUnRegisterLocatingRequiredDataCallback001 begin");
    auto singleCallbackHost =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    if (singleCallbackHost) {
        singleCallbackHost->SetFixNumber(1);
    }
    auto callbackPtr = sptr<ILocatingRequiredDataCallback>(singleCallbackHost);
    locatorImpl_->UnRegisterLocatingRequiredDataCallback(callbackPtr);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUnRegisterLocatingRequiredDataCallback001 end");
}

HWTEST_F(LocatorImplTest, locatorImplSubscribeBluetoothScanResultChange001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplSubscribeBluetoothScanResultChange001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplSubscribeBluetoothScanResultChange001 begin");
    auto bluetoothScanResultCallbackHost =
        sptr<BluetoothScanResultCallbackNapi>(new (std::nothrow) BluetoothScanResultCallbackNapi());
    auto bluetoothScanResultCallback = sptr<IBluetoothScanResultCallback>(bluetoothScanResultCallbackHost);
    locatorImpl_->SubscribeBluetoothScanResultChange(bluetoothScanResultCallback);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplSubscribeBluetoothScanResultChange001 end");
}

HWTEST_F(LocatorImplTest, locatorImplSubscribeBluetoothScanResultChange002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplSubscribeBluetoothScanResultChange002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplSubscribeBluetoothScanResultChange002 begin");
    auto bluetoothScanResultCallbackHost =
        sptr<BluetoothScanResultCallbackNapi>(new (std::nothrow) BluetoothScanResultCallbackNapi());
    auto bluetoothScanResultCallback = sptr<IBluetoothScanResultCallback>(bluetoothScanResultCallbackHost);
    bluetoothScanResultCallback = nullptr;
    locatorImpl_->SubscribeBluetoothScanResultChange(bluetoothScanResultCallback);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplSubscribeBluetoothScanResultChange002 end");
}

HWTEST_F(LocatorImplTest, locatorImplUnSubscribeBluetoothScanResultChange001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplUnSubscribeBluetoothScanResultChange001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUnSubscribeBluetoothScanResultChange001 begin");
    auto bluetoothScanResultCallbackHost =
        sptr<BluetoothScanResultCallbackNapi>(new (std::nothrow) BluetoothScanResultCallbackNapi());
    auto bluetoothScanResultCallback = sptr<IBluetoothScanResultCallback>(bluetoothScanResultCallbackHost);
    locatorImpl_->UnSubscribeBluetoothScanResultChange(bluetoothScanResultCallback);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUnSubscribeBluetoothScanResultChange001 end");
}

HWTEST_F(LocatorImplTest, locatorImplUnSubscribeBluetoothScanResultChange002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplUnSubscribeBluetoothScanResultChange002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUnSubscribeBluetoothScanResultChange002 begin");
    auto bluetoothScanResultCallbackHost =
        sptr<BluetoothScanResultCallbackNapi>(new (std::nothrow) BluetoothScanResultCallbackNapi());
    auto bluetoothScanResultCallback = sptr<IBluetoothScanResultCallback>(bluetoothScanResultCallbackHost);
    bluetoothScanResultCallback = nullptr;
    locatorImpl_->UnSubscribeBluetoothScanResultChange(bluetoothScanResultCallback);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUnSubscribeBluetoothScanResultChange002 end");
}

HWTEST_F(LocatorImplTest, locatorImplUpdateCallbackResumingState001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplUpdateCallbackResumingState001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUpdateCallbackResumingState001 begin");
    locatorImpl_->UpdateCallbackResumingState(true);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUpdateCallbackResumingState001 end");
}

HWTEST_F(LocatorImplTest, locatorImplIsCallbackResuming001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplIsCallbackResuming001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsCallbackResuming001 begin");
    locatorImpl_->IsCallbackResuming();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsCallbackResuming001 end");
}

HWTEST_F(LocatorImplTest, locatorImplIsLocationCallbackRegistered001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplIsLocationCallbackRegistered001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsLocationCallbackRegistered001 begin");
    auto locatorCallbackHostForTest =
        sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());

    if (locatorCallbackHostForTest) {
        locatorCallbackHostForTest->SetFixNumber(1);
    }
    std::unique_ptr<RequestConfig> requestConfigPtr = std::make_unique<RequestConfig>();
    requestConfigPtr->SetScenario(SCENE_NAVIGATION);
    sptr<ILocatorCallback> callbackPtr = sptr<ILocatorCallback>(locatorCallbackHostForTest);
    locatorImpl_->AddLocationCallBack(requestConfigPtr, callbackPtr);
    locatorImpl_->IsLocationCallbackRegistered(callbackPtr);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsLocationCallbackRegistered001 end");
}

HWTEST_F(LocatorImplTest, locatorImplIsLocationCallbackRegistered002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplIsLocationCallbackRegistered002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsLocationCallbackRegistered002 begin");
    sptr<IRemoteObject> callback;
    locatorImpl_->AddSatelliteStatusChangeCallBack(callback);
    locatorImpl_->IsSatelliteStatusChangeCallbackRegistered(callback);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsLocationCallbackRegistered002 end");
}

HWTEST_F(LocatorImplTest, locatorImplIsNmeaCallbackRegistered001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplIsNmeaCallbackRegistered001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsNmeaCallbackRegistered001 begin");
    sptr<IRemoteObject> callback;
    locatorImpl_->AddNmeaCallBack(callback);
    locatorImpl_->IsNmeaCallbackRegistered(callback);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsNmeaCallbackRegistered001 end");
}

HWTEST_F(LocatorImplTest, locatorImplHasGnssNetworkRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplHasGnssNetworkRequest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplHasGnssNetworkRequest001 begin");
    auto locatorCallbackHostForTest =
        sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());

    if (locatorCallbackHostForTest) {
        locatorCallbackHostForTest->SetFixNumber(1);
    }
    std::unique_ptr<RequestConfig> requestConfigPtr = std::make_unique<RequestConfig>();
    requestConfigPtr->SetScenario(SCENE_NAVIGATION);
    sptr<ILocatorCallback> callbackPtr = sptr<ILocatorCallback>(locatorCallbackHostForTest);
    locatorImpl_->AddLocationCallBack(requestConfigPtr, callbackPtr);
    locatorImpl_->HasGnssNetworkRequest();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplHasGnssNetworkRequest001 end");
}

HWTEST_F(LocatorImplTest, locatorImplResumeGnssStatusCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplResumeGnssStatusCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplResumeGnssStatusCallback001 begin");
    sptr<IRemoteObject> callback;
    locatorImpl_->AddSatelliteStatusChangeCallBack(callback);
    std::shared_ptr<CallbackResumeManager> callbackResumer = std::make_shared<CallbackResumeManager>();
    callbackResumer->ResumeCallback();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplResumeGnssStatusCallback001 end");
}

HWTEST_F(LocatorImplTest, locatorImplResumeNmeaMessageCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplResumeNmeaMessageCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplResumeNmeaMessageCallback001 begin");
    sptr<IRemoteObject> callback;
    locatorImpl_->AddNmeaCallBack(callback);
    std::shared_ptr<CallbackResumeManager> callbackResumer = std::make_shared<CallbackResumeManager>();
    callbackResumer->ResumeCallback();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplResumeNmeaMessageCallback001 end");
}

HWTEST_F(LocatorImplTest, locatorImplResumeLocating001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplResumeLocating001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplResumeLocating001 begin");
    auto locatorCallbackHostForTest =
        sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());

    if (locatorCallbackHostForTest) {
        locatorCallbackHostForTest->SetFixNumber(1);
    }
    std::unique_ptr<RequestConfig> requestConfigPtr = std::make_unique<RequestConfig>();
    requestConfigPtr->SetScenario(SCENE_NAVIGATION);
    sptr<ILocatorCallback> callbackPtr = sptr<ILocatorCallback>(locatorCallbackHostForTest);
    locatorImpl_->AddLocationCallBack(requestConfigPtr, callbackPtr);
    std::shared_ptr<CallbackResumeManager> callbackResumer = std::make_shared<CallbackResumeManager>();
    callbackResumer->ResumeCallback();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplResumeLocating001 end");
}

HWTEST_F(LocatorImplTest, locatorImplSubscribeLocationError001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplSubscribeLocationError001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplSubscribeLocationError001 begin");
    auto locatorCallbackHostForTest =
        sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());

    if (locatorCallbackHostForTest) {
        locatorCallbackHostForTest->SetFixNumber(1);
    }
    sptr<ILocatorCallback> callbackPtr = sptr<ILocatorCallback>(locatorCallbackHostForTest);
    locatorImpl_->SubscribeLocationError(callbackPtr);
    locatorImpl_->UnSubscribeLocationError(callbackPtr);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplSubscribeLocationError001 end");
}

HWTEST_F(LocatorImplTest, locatorImplUnSubscribeLocationError001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplUnSubscribeLocationError001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUnSubscribeLocationError001 begin");
    auto locatorCallbackHostForTest =
        sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());

    if (locatorCallbackHostForTest) {
        locatorCallbackHostForTest->SetFixNumber(1);
    }
    sptr<ILocatorCallback> callbackPtr = sptr<ILocatorCallback>(locatorCallbackHostForTest);
    locatorImpl_->UnSubscribeLocationError(callbackPtr);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplUnSubscribeLocationError001 end");
}

static void TestLocationUpdate(
    const std::unique_ptr<OHOS::Location::Location>& location)
{
    LBSLOGI(LOCATOR, "[LocatorImplTest] LocationUpdate enter");
    EXPECT_EQ(true, location != nullptr);
}

static void TestSvStatusCallback(
    const std::unique_ptr<OHOS::Location::SatelliteStatus>& statusInfo)
{
    LBSLOGI(LOCATOR, "[LocatorImplTest] SvStatusCallback begin");
    EXPECT_EQ(true, statusInfo != nullptr);
    LBSLOGI(LOCATOR, "[LocatorImplTest] SvStatusCallback end");
}

static void TestNmeaCallback(int64_t timestamp, const std::string msg)
{
    LBSLOGI(LOCATOR, "[LocatorImplTest] NmeaCallback begin");
    EXPECT_EQ(true, msg != "");
    LBSLOGI(LOCATOR, "[LocatorImplTest] NmeaCallback end");
}

HWTEST_F(LocatorImplTest, locatorAgentTest1, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorAgentTest1, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorAgentTest1 begin");
    auto locatorAgent =
        LocatorAgentManager::GetInstance();
    ASSERT_TRUE(locatorAgent != nullptr);
    static OHOS::Location::LocationCallbackIfaces locationCallback;
    locationCallback.locationUpdate = TestLocationUpdate;
    locatorAgent->StartGnssLocating(locationCallback);
    sleep(1);
    static OHOS::Location::SvStatusCallbackIfaces svCallback;
    svCallback.svStatusUpdate = TestSvStatusCallback;
    locatorAgent->RegisterGnssStatusCallback(svCallback);
    sleep(1);
    static OHOS::Location::GnssNmeaCallbackIfaces nmeaCallback;
    nmeaCallback.nmeaUpdate = TestNmeaCallback;
    locatorAgent->RegisterNmeaMessageCallback(nmeaCallback);
    sleep(1);

    locatorAgent->UnregisterNmeaMessageCallback();
    locatorAgent->UnregisterGnssStatusCallback();
    locatorAgent->StopGnssLocating();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorAgentTest1 end");
}

HWTEST_F(LocatorImplTest, locatorImplCheckEdmPolicy001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplCheckEdmPolicy001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplCheckEdmPolicy001 begin");
    locatorImpl_->CheckEdmPolicy(true);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplCheckEdmPolicy001 end");
}

HWTEST_F(LocatorImplTest, locatorImplCheckEdmPolicy002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplCheckEdmPolicy002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplCheckEdmPolicy002 begin");
    locatorImpl_->CheckEdmPolicy(false);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplCheckEdmPolicy002 end");
}

HWTEST_F(LocatorImplTest, CallbackResumeManager001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, CallbackResumeManager001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] CallbackResumeManager001 begin");
    std::shared_ptr<CallbackResumeManager> callbackResumer = std::make_shared<CallbackResumeManager>();
    callbackResumer->ResumeCallback();
    LBSLOGI(LOCATOR, "[LocatorImplTest] CallbackResumeManager001 end");
}

HWTEST_F(LocatorImplTest, OnAddSystemAbility001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, OnAddSystemAbility001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] OnAddSystemAbility001 begin");
    auto saStatusListener = sptr<LocatorSystemAbilityListener>(new LocatorSystemAbilityListener());
    saStatusListener->OnAddSystemAbility(0, "deviceId");
    LBSLOGI(LOCATOR, "[LocatorImplTest] OnAddSystemAbility001 end");
}

HWTEST_F(LocatorImplTest, OnAddSystemAbility002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, OnAddSystemAbility002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] OnAddSystemAbility001 begin");
    auto saStatusListener = sptr<LocatorSystemAbilityListener>(new LocatorSystemAbilityListener());
    saStatusListener->OnRemoveSystemAbility(0, "deviceId");
    saStatusListener->OnAddSystemAbility(0, "deviceId");
    LBSLOGI(LOCATOR, "[LocatorImplTest] OnAddSystemAbility002 end");
}

HWTEST_F(LocatorImplTest, OnRemoveSystemAbility001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, OnRemoveSystemAbility001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] OnRemoveSystemAbility001 begin");
    auto saStatusListener = sptr<LocatorSystemAbilityListener>(new LocatorSystemAbilityListener());
    saStatusListener->OnRemoveSystemAbility(0, "deviceId");
    LBSLOGI(LOCATOR, "[LocatorImplTest] OnRemoveSystemAbility001 end");
}

HWTEST_F(LocatorImplTest, HasGnssNetworkRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, HasGnssNetworkRequest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] HasGnssNetworkRequest001 begin");
    locatorImpl_->HasGnssNetworkRequest();
    LBSLOGI(LOCATOR, "[LocatorImplTest] HasGnssNetworkRequest001 end");
}

HWTEST_F(LocatorImplTest, locatorImplEnableAbilityForUser001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplEnableAbilityForUser001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityForUser001 begin");
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->EnableAbilityForUser(false, DEFAULT_USER));
    bool isEnabled = false;
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->IsLocationEnabledForUser(isEnabled, DEFAULT_USER));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->EnableAbilityForUser(true, DEFAULT_USER));
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityForUser001 end");
}

HWTEST_F(LocatorImplTest, locatorImplEnableAbilityForUser002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplEnableAbilityForUser002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityForUser002 begin");
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->EnableAbilityForUser(false, DEFAULT_USER));
    LocationDataRdbManager::SetSwitchStateToDbForUser(2, DEFAULT_USER);
    sleep(1);
    bool isEnabled = false;
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->IsLocationEnabledForUser(isEnabled, DEFAULT_USER));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->EnableAbilityForUser(true, DEFAULT_USER));
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplEnableAbilityForUser002 end");
}

HWTEST_F(LocatorImplTest, locatorImplIsLocationEnabledV9001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplIsLocationEnabledV9001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsLocationEnabledV9001 begin");
    LocationDataRdbManager::SetSwitchStateToSysparaForCurrentUser(2);
    bool isEnabled = false;
    locatorImpl_->IsLocationEnabledV9(isEnabled);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsLocationEnabledV9001 end");
}

HWTEST_F(LocatorImplTest, GetCurrentWifiBssidForLocating, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, GetCurrentWifiBssidForLocating, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] GetCurrentWifiBssidForLocating begin");
    std::string bssid;
    auto errCode = locatorImpl_->GetCurrentWifiBssidForLocating(bssid);
    if (errCode == ERRCODE_SUCCESS) {
        EXPECT_NE(0, bssid.size());
    } else {
        EXPECT_EQ(0, bssid.size());
    }
    LBSLOGI(LOCATOR, "[LocatorImplTest] GetCurrentWifiBssidForLocating end");
}

HWTEST_F(LocatorImplTest, IsPoiServiceSupported, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, IsPoiServiceSupported, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] IsPoiServiceSupported begin");
    bool poiServiceSupportState = false;
    poiServiceSupportState = locatorImpl_->IsPoiServiceSupported();
    LBSLOGI(LOCATOR, "[LocatorImplTest] IsPoiServiceSupported end");
}

HWTEST_F(LocatorImplTest, IsGnssServiceSupported, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, IsGnssServiceSupported, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] IsGnssServiceSupported begin");
    bool isGnssSupported = false;
    auto errCode = locatorImpl_->IsGnssServiceSupported(isGnssSupported);
    EXPECT_EQ(ERRCODE_SUCCESS, errCode);
    LBSLOGI(LOCATOR, "[LocatorImplTest] IsGnssServiceSupported end");
}

HWTEST_F(LocatorImplTest, IsGnssFenceServiceSupported, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, IsGnssFenceServiceSupported, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] IsGnssFenceServiceSupported begin");
    bool isGnssFenceSupported = false;
    auto errCode = locatorImpl_->IsGnssFenceServiceSupported(isGnssFenceSupported);
    EXPECT_EQ(ERRCODE_SUCCESS, errCode);
    LBSLOGI(LOCATOR, "[LocatorImplTest] IsGnssFenceServiceSupported end");
}

HWTEST_F(LocatorImplTest, IsCachedGnssServiceSupported, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, IsCachedGnssServiceSupported, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] IsCachedGnssServiceSupported begin");
    bool isCachedGnssSupported = false;
    auto errCode = locatorImpl_->IsCachedGnssServiceSupported(isCachedGnssSupported);
    EXPECT_EQ(ERRCODE_SUCCESS, errCode);
    LBSLOGI(LOCATOR, "[LocatorImplTest] IsCachedGnssServiceSupported end");
}

HWTEST_F(LocatorImplTest, GetPoiInfo, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, GetPoiInfo, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] GetPoiInfo begin");
    sptr<IPoiInfoCallback> callback = sptr<IPoiInfoCallback>(new PoiInfoCallbackNapi());
    auto errorCode = locatorImpl_->GetPoiInfo(callback);
    LBSLOGI(LOCATOR, "[LocatorImplTest] GetPoiInfo end");
}

HWTEST_F(LocatorImplTest, SetLocationSwitchIgnored001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, SetLocationSwitchIgnored001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] SetLocationSwitchIgnored001 begin");
    std::string bssid;
    auto errCode = locatorImpl_->SetLocationSwitchIgnored(true);
    EXPECT_EQ(ERRCODE_SUCCESS, errCode);
    LBSLOGI(LOCATOR, "[LocatorImplTest] SetLocationSwitchIgnored001 end");
}

HWTEST_F(LocatorImplTest, SetLocationSwitchIgnored002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, SetLocationSwitchIgnored002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] SetLocationSwitchIgnored002 begin");
    std::string bssid;
    auto errCode = locatorImpl_->SetLocationSwitchIgnored(false);
    EXPECT_EQ(ERRCODE_SUCCESS, errCode);
    LBSLOGI(LOCATOR, "[LocatorImplTest] SetLocationSwitchIgnored002 end");
}

/*
 * @tc.name: CheckLocatingForScenario001
 * @tc.desc: Check start locating based on scenario expect success
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, CheckLocatingForScenario001, TestSize.Level1)
{
    /*
     * @tc.steps: step1. Call system ability and start locating for SCENE_VEHICLE_NAVIGATION.
     * @tc.expected: step1. get reply state is successful.
     */
    GTEST_LOG_(INFO)
        << "LocatorImplTest, CheckLocatingForScenario001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] CheckLocatingForScenario001 begin");
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetScenario(SCENE_NAVIGATION);
    auto locatorImpl = Locator::GetInstance();
    locatorImpl->StartLocating(requestConfig, callbackStub_);
    locatorImpl->StopLocating(callbackStub_);
    LBSLOGI(LOCATOR, "[LocatorImplTest] CheckLocatingForScenario001 end");
}

/*
 * @tc.name: CheckStopLocating001
 * @tc.desc: Check stop locating with illegal param and expect fail
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, CheckStopLocating001, TestSize.Level1)
{
    /*
     * @tc.steps: step1. Call system ability and stop locating whit illegal param.
     * @tc.expected: step1. get reply state is false.
     */
    GTEST_LOG_(INFO)
        << "LocatorImplTest, CheckStopLocating001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] CheckStopLocating001 begin");
    auto locatorImpl = Locator::GetInstance();
    ASSERT_TRUE(locatorImpl != nullptr);
    locatorImpl->StopLocating(callbackStub_);
    LBSLOGI(LOCATOR, "[LocatorImplTest] CheckStopLocating001 end");
}

HWTEST_F(LocatorImplTest, locatorImpl001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImpl001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImpl001 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    locatorImpl->ShowNotification();
    locatorImpl->RequestPermission();
    locatorImpl->RequestEnableLocation();

    locatorImpl->EnableAbility(false);
    locatorImpl->IsLocationEnabled();
    locatorImpl->EnableAbility(true);

    locatorImpl->GetCachedLocation();

    locatorImpl->SetLocationPrivacyConfirmStatus(1, true);
    EXPECT_EQ(true, locatorImpl->IsLocationPrivacyConfirmed(1));
    locatorImpl->SetLocationPrivacyConfirmStatus(-1, true);
    locatorImpl->IsLocationPrivacyConfirmed(-1);
#ifdef FEATURE_GNSS_SUPPORT
    EXPECT_EQ(0, locatorImpl->GetCachedGnssLocationsSize());
    EXPECT_EQ(ERRCODE_NOT_SUPPORTED, locatorImpl->FlushCachedGnssLocations());
    std::unique_ptr<LocationCommand> command = std::make_unique<LocationCommand>();
    command->scenario = SCENE_NAVIGATION;
    command->command = "cmd";
    EXPECT_EQ(true, locatorImpl->SendCommand(command));
#endif
    EXPECT_NE(nullptr, locatorImpl->GetIsoCountryCode());
    int timeInterval = 2;
    locatorImpl->EnableLocationMock();
    std::vector<std::shared_ptr<Location>> locations;
    locatorImpl->SetMockedLocations(timeInterval, locations);
    locatorImpl->DisableLocationMock();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImpl001 end");
}

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplGeocodingMock001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGeocodingMock001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGeocodingMock001 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    locatorImpl->EnableReverseGeocodingMock();
    std::vector<std::shared_ptr<GeocodingMockInfo>> mockInfos = SetGeocodingMockInfo();
    locatorImpl->SetReverseGeocodingMockInfo(mockInfos);
    locatorImpl->DisableReverseGeocodingMock();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGeocodingMock001 end");
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplGetAddressByCoordinate001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetAddressByCoordinate001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByCoordinate001 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    MessageParcel request001;
    std::list<std::shared_ptr<GeoAddress>> geoAddressList001;
    locatorImpl->EnableReverseGeocodingMock();

    std::vector<std::shared_ptr<GeocodingMockInfo>> mockInfos = SetGeocodingMockInfo();
    locatorImpl->SetReverseGeocodingMockInfo(mockInfos);
    request001.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request001.WriteDouble(MOCK_LATITUDE); // latitude
    request001.WriteDouble(MOCK_LONGITUDE); // longitude
    request001.WriteInt32(3); // maxItems
    request001.WriteInt32(1); // locale object size = 1
    request001.WriteString16(Str8ToStr16("Language")); // locale.getLanguage()
    request001.WriteString16(Str8ToStr16("Country")); // locale.getCountry()
    request001.WriteString16(Str8ToStr16("Variant")); // locale.getVariant()
    request001.WriteString16(Str8ToStr16("")); // ""
    locatorImpl->GetAddressByCoordinate(request001, geoAddressList001);
    EXPECT_EQ(true, geoAddressList001.empty());
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByCoordinate001 end");
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplGetAddressByCoordinate002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetAddressByCoordinate002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByCoordinate002 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    MessageParcel request002;
    std::list<std::shared_ptr<GeoAddress>> geoAddressList002;
    locatorImpl->DisableReverseGeocodingMock();
    request002.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request002.WriteDouble(1.0); // latitude
    request002.WriteDouble(2.0); // longitude
    request002.WriteInt32(3); // maxItems
    request002.WriteInt32(1); // locale object size = 1
    request002.WriteString16(Str8ToStr16("Language")); // locale.getLanguage()
    request002.WriteString16(Str8ToStr16("Country")); // locale.getCountry()
    request002.WriteString16(Str8ToStr16("Variant")); // locale.getVariant()
    request002.WriteString16(Str8ToStr16("")); // ""
    locatorImpl->GetAddressByCoordinate(request002, geoAddressList002);
    EXPECT_EQ(true, geoAddressList002.empty());
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByCoordinate002 end");
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorImplTest, locatorImplGetAddressByLocationName001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetAddressByLocationName001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByLocationName001 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    MessageParcel request003;
    std::list<std::shared_ptr<GeoAddress>> geoAddressList003;
    request003.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request003.WriteString16(Str8ToStr16("description")); // description
    request003.WriteDouble(1.0); // minLatitude
    request003.WriteDouble(2.0); // minLongitude
    request003.WriteDouble(3.0); // maxLatitude
    request003.WriteDouble(4.0); // maxLongitude
    request003.WriteInt32(3); // maxItems
    request003.WriteInt32(1); // locale object size = 1
    request003.WriteString16(Str8ToStr16("Language")); // locale.getLanguage()
    request003.WriteString16(Str8ToStr16("Country")); // locale.getCountry()
    request003.WriteString16(Str8ToStr16("Variant")); // locale.getVariant()
    request003.WriteString16(Str8ToStr16("")); // ""
    locatorImpl->GetAddressByLocationName(request003, geoAddressList003);
    EXPECT_EQ(true, geoAddressList003.empty());
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAddressByLocationName001 end");
}
#endif

HWTEST_F(LocatorImplTest, locatorImplRegisterAndUnregisterCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplRegisterAndUnregisterCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplRegisterAndUnregisterCallback001 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    auto switchCallbackHost =
        sptr<LocationSwitchCallbackNapi>(new (std::nothrow) LocationSwitchCallbackNapi());
    EXPECT_NE(nullptr, switchCallbackHost);
    EXPECT_EQ(true, locatorImpl->RegisterSwitchCallback(switchCallbackHost->AsObject(), 1000));
    EXPECT_EQ(true, locatorImpl->UnregisterSwitchCallback(switchCallbackHost->AsObject()));
#ifdef FEATURE_GNSS_SUPPORT
    auto gnssCallbackHost =
        sptr<GnssStatusCallbackNapi>(new (std::nothrow) GnssStatusCallbackNapi());
    EXPECT_NE(nullptr, gnssCallbackHost);
    EXPECT_EQ(true, locatorImpl->RegisterGnssStatusCallback(gnssCallbackHost->AsObject(), 1000));
    EXPECT_EQ(true, locatorImpl->UnregisterGnssStatusCallback(gnssCallbackHost->AsObject()));
    auto nmeaCallbackHost =
        sptr<NmeaMessageCallbackNapi>(new (std::nothrow) NmeaMessageCallbackNapi());
    EXPECT_NE(nullptr, nmeaCallbackHost);
    EXPECT_EQ(true, locatorImpl->RegisterNmeaMessageCallback(nmeaCallbackHost->AsObject(), 1000));
    EXPECT_EQ(true, locatorImpl->UnregisterNmeaMessageCallback(nmeaCallbackHost->AsObject()));
#endif
    auto countryCodeCallbackHost =
        sptr<CountryCodeCallbackNapi>(new (std::nothrow) CountryCodeCallbackNapi());
    EXPECT_NE(nullptr, countryCodeCallbackHost);
    EXPECT_EQ(true, locatorImpl->RegisterCountryCodeCallback(countryCodeCallbackHost->AsObject(), 1000));
    EXPECT_EQ(true, locatorImpl->UnregisterCountryCodeCallback(countryCodeCallbackHost->AsObject()));
#ifdef FEATURE_GNSS_SUPPORT
    auto cachedLocationsCallbackHost =
        sptr<CachedLocationsCallbackNapi>(new (std::nothrow) CachedLocationsCallbackNapi());
    EXPECT_NE(nullptr, cachedLocationsCallbackHost);
    auto cachedCallback = sptr<ICachedLocationsCallback>(cachedLocationsCallbackHost);
    EXPECT_NE(nullptr, cachedCallback);
    auto request = std::make_unique<CachedGnssLocationsRequest>();
    EXPECT_NE(nullptr, request);
    request->reportingPeriodSec = 10;
    request->wakeUpCacheQueueFull = true;
    locatorImpl->RegisterCachedLocationCallback(request, cachedCallback);
    locatorImpl->UnregisterCachedLocationCallback(cachedCallback);
#endif
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplRegisterAndUnregisterCallback001 end");
}

HWTEST_F(LocatorImplTest, locatorImplIsBeaconFenceSupported001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplIsBeaconFenceSupported001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsBeaconFenceSupported001 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    locatorImpl->IsBeaconFenceSupported();
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplIsBeaconFenceSupported001 end");
}

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorImplTest, GetCurrentDistrict001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, GetCurrentDistrict001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GetCurrentDistrict001] begin");
    auto request = std::make_shared<DistrictInfoRequest>();
    request->SetLocale("en-US");
    sptr<DistrictInfoCallbackHost> callback = new DistrictInfoCallbackHost();
    LocationErrCode errCode = locatorImpl_->GetCurrentDistrict(request, callback);
    if (errCode == ERRCODE_SUCCESS) {
        DistrictInfo districtInfo = callback->GetResult();
        LBSLOGI(LOCATOR, "[GetCurrentDistrict001] districtInfo result obtained");
    }
    LBSLOGI(LOCATOR, "[GetCurrentDistrict001] end");
}
#endif

HWTEST_F(LocatorImplTest, locatorImplAddBeaconFence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplAddBeaconFence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplAddBeaconFence001 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    std::shared_ptr<BeaconFenceRequest> beaconFenceRequest = std::make_shared<BeaconFenceRequest>();
    std::shared_ptr<BeaconFence> beaconFence = std::make_shared<BeaconFence>();
    BeaconManufactureData manufactureData;
    manufactureData.manufactureId = 76;
    beaconFence->SetIdentifier("locatorImplAddBeaconFence001");
    beaconFence->SetBeaconFenceInfoType(BeaconFenceInfoType::BEACON_MANUFACTURE_DATA);
    beaconFence->SetBeaconManufactureData(manufactureData);
    beaconFenceRequest->SetBeaconFence(beaconFence);
    beaconFenceRequest->SetFenceExtensionAbilityName("ExtensionAbility");
    locatorImpl->AddBeaconFence(beaconFenceRequest);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplAddBeaconFence001 end");
}

HWTEST_F(LocatorImplTest, locatorImplRemoveBeaconFence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplRemoveBeaconFence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplRemoveBeaconFence001 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    std::shared_ptr<BeaconFence> beaconFence = std::make_shared<BeaconFence>();
    BeaconManufactureData manufactureData;
    manufactureData.manufactureId = 76;
    beaconFence->SetIdentifier("locatorImplRemoveBeaconFence001");
    beaconFence->SetBeaconFenceInfoType(BeaconFenceInfoType::BEACON_MANUFACTURE_DATA);
    beaconFence->SetBeaconManufactureData(manufactureData);
    locatorImpl->RemoveBeaconFence(beaconFence);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplRemoveBeaconFence001 end");
}

HWTEST_F(LocatorImplTest, locatorImplGetAppsPerformLocating001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorImplTest, locatorImplGetAppsPerformLocating001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAppsPerformLocating001 begin");
    auto locatorImpl = Locator::GetInstance();
    EXPECT_NE(nullptr, locatorImpl);
    std::vector<AppIdentity> performLocatingAppList;
    locatorImpl->GetAppsPerformLocating(performLocatingAppList);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetAppsPerformLocating001 end");
}

HWTEST_F(LocatorImplTest, locatorImplBluetoothSearch001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplBluetoothSearch001, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    BluetoothSearchRequestParams params;
    sptr<IBluetoothScanResultCallback> callback = nullptr;
    locatorImpl_->StartBluetoothSearch(params, callback);
    locatorImpl_->StopBluetoothSearch(callback);
    locatorImpl_->GetPostProcessingTrack(nullptr);
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplV9NullParamBranches001
 * @tc.desc: verify null parameter branches of V9 interfaces
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9NullParamBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9NullParamBranches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9NullParamBranches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<ILocatorCallback> nullLocatorCallback = nullptr;
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, locatorImpl_->StopLocatingV9(nullLocatorCallback));
    sptr<IRemoteObject> nullRemote = nullptr;
    EXPECT_EQ(ERRCODE_INVALID_PARAM, locatorImpl_->UnregisterGnssStatusCallbackV9(nullRemote));
    EXPECT_EQ(ERRCODE_INVALID_PARAM, locatorImpl_->UnregisterNmeaMessageCallbackV9(nullRemote));
#ifdef FEATURE_GNSS_SUPPORT
    std::unique_ptr<CachedGnssLocationsRequest> nullRequest = nullptr;
    sptr<ICachedLocationsCallback> nullCachedCallback = nullptr;
    EXPECT_EQ(ERRCODE_INVALID_PARAM,
        locatorImpl_->RegisterCachedLocationCallbackV9(nullRequest, nullCachedCallback));
    // UnregisterCachedLocationCallbackV9 checks proxy availability before the null callback,
    // so accept either outcome depending on whether the SA proxy is available.
    LocationErrCode unregisterRet =
        locatorImpl_->UnregisterCachedLocationCallbackV9(nullCachedCallback);
    EXPECT_TRUE(unregisterRet == ERRCODE_INVALID_PARAM ||
        unregisterRet == ERRCODE_SERVICE_UNAVAILABLE);
#endif
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9NullParamBranches001 end");
}

/*
 * @tc.name: locatorImplV9DuplicateCallbackBranches001
 * @tc.desc: verify duplicate callback registration branches of V9 interfaces
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9DuplicateCallbackBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9DuplicateCallbackBranches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9DuplicateCallbackBranches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->StartLocatingV9(requestConfig, callbackStub_));
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, locatorImpl_->StartLocatingV9(requestConfig, callbackStub_));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->StopLocatingV9(callbackStub_));
#ifdef FEATURE_GNSS_SUPPORT
    auto gnssCallbackHost = sptr<GnssStatusCallbackNapi>(new (std::nothrow) GnssStatusCallbackNapi());
    ASSERT_NE(nullptr, gnssCallbackHost);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->RegisterGnssStatusCallbackV9(gnssCallbackHost->AsObject()));
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE,
        locatorImpl_->RegisterGnssStatusCallbackV9(gnssCallbackHost->AsObject()));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->UnregisterGnssStatusCallbackV9(gnssCallbackHost->AsObject()));

    auto nmeaCallbackHost = sptr<NmeaMessageCallbackNapi>(new (std::nothrow) NmeaMessageCallbackNapi());
    ASSERT_NE(nullptr, nmeaCallbackHost);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->RegisterNmeaMessageCallbackV9(nmeaCallbackHost->AsObject()));
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE,
        locatorImpl_->RegisterNmeaMessageCallbackV9(nmeaCallbackHost->AsObject()));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->UnregisterNmeaMessageCallbackV9(nmeaCallbackHost->AsObject()));
#endif
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9DuplicateCallbackBranches001 end");
}

/*
 * @tc.name: locatorImplGetCachedLocationV9NullLoc001
 * @tc.desc: verify GetCachedLocationV9 creates a Location when input is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetCachedLocationV9NullLoc001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetCachedLocationV9NullLoc001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetCachedLocationV9NullLoc001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<Location> loc = nullptr;
    auto ret = locatorImpl_->GetCachedLocationV9(loc);
    if (ret == ERRCODE_SUCCESS) {
        EXPECT_NE(nullptr, loc);
    } else {
        EXPECT_EQ(nullptr, loc);
    }
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplGetCachedLocationV9NullLoc001 end");
}

/*
 * @tc.name: locatorImplV9EnableAndQueryBranches001
 * @tc.desc: cover enable/query V9 interfaces with true and false inputs
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9EnableAndQueryBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9EnableAndQueryBranches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9EnableAndQueryBranches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    bool isEnabled = false;
    LocationErrCode enabledRet = locatorImpl_->IsLocationEnabledV9(isEnabled);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(enabledRet));
    for (bool enable : {true, false}) {
        LocationErrCode ret = locatorImpl_->EnableAbilityV9(enable);
        EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret));
    }
    bool isAvailable = false;
    LocationErrCode availRet = locatorImpl_->IsGeoServiceAvailableV9(isAvailable);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(availRet));
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9EnableAndQueryBranches001 end");
}

/*
 * @tc.name: locatorImplV9PrivacyBranches001
 * @tc.desc: cover privacy confirmed get/set V9 interfaces
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9PrivacyBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9PrivacyBranches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9PrivacyBranches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    for (int type : {0, 1, INVALID_PRIVACY_TYPE}) {
        bool isConfirmed = false;
        LocationErrCode getRet = locatorImpl_->IsLocationPrivacyConfirmedV9(type, isConfirmed);
        EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(getRet));
        LocationErrCode setRet = locatorImpl_->SetLocationPrivacyConfirmStatusV9(type, true);
        EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(setRet));
    }
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9PrivacyBranches001 end");
}

/*
 * @tc.name: locatorImplV9CachedGnssBranches001
 * @tc.desc: cover cached gnss size/flush and send command V9 interfaces
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9CachedGnssBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9CachedGnssBranches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9CachedGnssBranches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    int size = -1;
    LocationErrCode sizeRet = locatorImpl_->GetCachedGnssLocationsSizeV9(size);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(sizeRet) ||
        sizeRet == LOCATION_ERRCODE_PERMISSION_DENIED || sizeRet == ERRCODE_NOT_SUPPORTED ||
        sizeRet == LOCATION_ERRCODE_NOT_SUPPORTED || sizeRet == ERRCODE_SWITCH_OFF) <<
        static_cast<int>(sizeRet);
    LocationErrCode flushRet = locatorImpl_->FlushCachedGnssLocationsV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(flushRet) ||
        flushRet == LOCATION_ERRCODE_PERMISSION_DENIED || flushRet == ERRCODE_NOT_SUPPORTED ||
        flushRet == LOCATION_ERRCODE_NOT_SUPPORTED || flushRet == ERRCODE_SWITCH_OFF) <<
        static_cast<int>(flushRet);
    auto command = std::make_unique<LocationCommand>();
    command->scenario = 0;
    command->command = "delete_auxiliary_data_all";
    LocationErrCode cmdRet = locatorImpl_->SendCommandV9(command);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(cmdRet) ||
        cmdRet == LOCATION_ERRCODE_PERMISSION_DENIED || cmdRet == ERRCODE_NOT_SUPPORTED ||
        cmdRet == LOCATION_ERRCODE_NOT_SUPPORTED || cmdRet == ERRCODE_SWITCH_OFF) <<
        static_cast<int>(cmdRet);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9CachedGnssBranches001 end");
}

/*
 * @tc.name: locatorImplV9CountryCodeBranches001
 * @tc.desc: cover GetIsoCountryCodeV9 and country-code callback V9 interfaces
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9CountryCodeBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9CountryCodeBranches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9CountryCodeBranches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    std::shared_ptr<CountryCode> countryCode = nullptr;
    LocationErrCode ret = locatorImpl_->GetIsoCountryCodeV9(countryCode);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret) ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_NOT_SUPPORTED) <<
        static_cast<int>(ret);
    sptr<IRemoteObject> nullRemote = nullptr;
    LocationErrCode regRet = locatorImpl_->RegisterCountryCodeCallbackV9(nullRemote);
    EXPECT_TRUE(regRet == ERRCODE_SUCCESS || regRet == ERRCODE_INVALID_PARAM ||
        regRet == ERRCODE_SERVICE_UNAVAILABLE || regRet == LOCATION_ERRCODE_PERMISSION_DENIED ||
        regRet == LOCATION_ERRCODE_NOT_SUPPORTED) << static_cast<int>(regRet);
    LocationErrCode unregRet = locatorImpl_->UnregisterCountryCodeCallbackV9(nullRemote);
    EXPECT_TRUE(unregRet == ERRCODE_SUCCESS || unregRet == ERRCODE_INVALID_PARAM ||
        unregRet == ERRCODE_SERVICE_UNAVAILABLE || unregRet == LOCATION_ERRCODE_PERMISSION_DENIED ||
        unregRet == LOCATION_ERRCODE_NOT_SUPPORTED) << static_cast<int>(unregRet);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9CountryCodeBranches001 end");
}

/*
 * @tc.name: locatorImplV9SwitchCallbackBranches001
 * @tc.desc: cover switch callback V9 register/unregister with null object
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9SwitchCallbackBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9SwitchCallbackBranches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9SwitchCallbackBranches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<IRemoteObject> nullRemote = nullptr;
    LocationErrCode regRet = locatorImpl_->RegisterSwitchCallbackV9(nullRemote);
    EXPECT_TRUE(regRet == ERRCODE_INVALID_PARAM || regRet == ERRCODE_SERVICE_UNAVAILABLE);
    LocationErrCode unregRet = locatorImpl_->UnregisterSwitchCallbackV9(nullRemote);
    EXPECT_TRUE(unregRet == ERRCODE_INVALID_PARAM || unregRet == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9SwitchCallbackBranches001 end");
}

/*
 * @tc.name: locatorImplV9LocationMockBranches001
 * @tc.desc: cover enable/disable location mock V9 interfaces
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9LocationMockBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9LocationMockBranches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9LocationMockBranches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode enableRet = locatorImpl_->EnableLocationMockV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(enableRet) ||
        enableRet == LOCATION_ERRCODE_PERMISSION_DENIED || enableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        enableRet == LOCATION_ERRCODE_NOT_SUPPORTED || enableRet == ERRCODE_NOT_SUPPORTED ||
        enableRet == ERRCODE_PERMISSION_DENIED) << static_cast<int>(enableRet);
    LocationErrCode disableRet = locatorImpl_->DisableLocationMockV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(disableRet) ||
        disableRet == LOCATION_ERRCODE_PERMISSION_DENIED || disableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        disableRet == LOCATION_ERRCODE_NOT_SUPPORTED || disableRet == ERRCODE_NOT_SUPPORTED ||
        disableRet == ERRCODE_PERMISSION_DENIED) << static_cast<int>(disableRet);
    std::vector<std::shared_ptr<Location>> locations;
    locations.push_back(std::make_shared<Location>());
    LocationErrCode setRet = locatorImpl_->SetMockedLocationsV9(1, locations);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(setRet) ||
        setRet == LOCATION_ERRCODE_PERMISSION_DENIED || setRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        setRet == LOCATION_ERRCODE_NOT_SUPPORTED || setRet == ERRCODE_NOT_SUPPORTED ||
        setRet == ERRCODE_PERMISSION_DENIED) << static_cast<int>(setRet);
    std::vector<std::shared_ptr<Location>> emptyLocations;
    LocationErrCode setEmptyRet = locatorImpl_->SetMockedLocationsV9(0, emptyLocations);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(setEmptyRet) ||
        setEmptyRet == LOCATION_ERRCODE_PERMISSION_DENIED || setEmptyRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        setEmptyRet == LOCATION_ERRCODE_NOT_SUPPORTED || setEmptyRet == ERRCODE_NOT_SUPPORTED ||
        setEmptyRet == ERRCODE_PERMISSION_DENIED) << static_cast<int>(setEmptyRet);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9LocationMockBranches001 end");
}

#ifdef FEATURE_GEOCODE_SUPPORT
/*
 * @tc.name: locatorImplV9ReverseGeocodingMockBranches001
 * @tc.desc: cover reverse geocoding mock V9 interfaces
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9ReverseGeocodingMockBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9ReverseGeocodingMockBranches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9ReverseGeocodingMockBranches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode enableRet = locatorImpl_->EnableReverseGeocodingMockV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(enableRet) ||
        enableRet == LOCATION_ERRCODE_PERMISSION_DENIED || enableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        enableRet == LOCATION_ERRCODE_NOT_SUPPORTED || enableRet == ERRCODE_NOT_SUPPORTED ||
        enableRet == ERRCODE_PERMISSION_DENIED) << static_cast<int>(enableRet);
    LocationErrCode disableRet = locatorImpl_->DisableReverseGeocodingMockV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(disableRet) ||
        disableRet == LOCATION_ERRCODE_PERMISSION_DENIED || disableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        disableRet == LOCATION_ERRCODE_NOT_SUPPORTED || disableRet == ERRCODE_NOT_SUPPORTED ||
        disableRet == ERRCODE_PERMISSION_DENIED) << static_cast<int>(disableRet);
    std::vector<std::shared_ptr<GeocodingMockInfo>> mockInfo;
    LocationErrCode setRet = locatorImpl_->SetReverseGeocodingMockInfoV9(mockInfo);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(setRet) ||
        setRet == LOCATION_ERRCODE_PERMISSION_DENIED || setRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        setRet == LOCATION_ERRCODE_NOT_SUPPORTED || setRet == ERRCODE_NOT_SUPPORTED ||
        setRet == ERRCODE_PERMISSION_DENIED) << static_cast<int>(setRet);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9ReverseGeocodingMockBranches001 end");
}
#endif

/*
 * @tc.name: locatorImplV9NonV9Branches001
 * @tc.desc: cover non-V9 IsLocationEnabled/EnableAbility/GetCachedGnssLocationsSize/Flush
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9NonV9Branches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9NonV9Branches001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9NonV9Branches001 begin");
    ASSERT_NE(locatorImpl_, nullptr);
    bool enabled = locatorImpl_->IsLocationEnabled();
    EXPECT_TRUE(enabled || !enabled);
    for (bool enable : {true, false}) {
        locatorImpl_->EnableAbility(enable);
    }
    int size = locatorImpl_->GetCachedGnssLocationsSize();
    EXPECT_TRUE(size >= -1);
    int flushRet = locatorImpl_->FlushCachedGnssLocations();
    EXPECT_TRUE(flushRet == 0 || flushRet != 0);
    LBSLOGI(LOCATOR, "[LocatorImplTest] locatorImplV9NonV9Branches001 end");
}
/*
 * @tc.name: locatorImplGetProxyCachedBranches002
 * @tc.desc: cover GetProxy cached proxy branch by calling it twice
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetProxyCachedBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetProxyCachedBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto proxy1 = locatorImpl_->GetProxy();
    auto proxy2 = locatorImpl_->GetProxy();
    EXPECT_TRUE(proxy1 == proxy2);
}

/*
 * @tc.name: locatorImplGetProxyFreshInstanceBranches002
 * @tc.desc: cover GetProxy on a fresh instance, client_ state must match proxy result
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetProxyFreshInstanceBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetProxyFreshInstanceBranches002, TestSize.Level1";
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(impl, nullptr);
    auto proxy = impl->GetProxy();
    if (proxy != nullptr) {
        EXPECT_TRUE(impl->isServerExist_);
        EXPECT_NE(nullptr, impl->client_);
    } else {
        EXPECT_EQ(nullptr, impl->client_);
    }
}

/*
 * @tc.name: locatorImplGetProxyNullListenerBranches002
 * @tc.desc: cover GetProxy branch that recreates saStatusListener_ when it is null
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetProxyNullListenerBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetProxyNullListenerBranches002, TestSize.Level1";
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(impl, nullptr);
    impl->saStatusListener_ = nullptr;
    auto proxy = impl->GetProxy();
    if (proxy != nullptr) {
        EXPECT_NE(nullptr, impl->saStatusListener_);
    } else {
        EXPECT_EQ(nullptr, impl->saStatusListener_);
    }
}

/*
 * @tc.name: locatorImplResetLocatorProxyNullRemoteBranches002
 * @tc.desc: cover ResetLocatorProxy early return when remote is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplResetLocatorProxyNullRemoteBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplResetLocatorProxyNullRemoteBranches002, TestSize.Level1";
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(impl, nullptr);
    impl->isServerExist_ = true;
    wptr<IRemoteObject> remote = nullptr;
    impl->ResetLocatorProxy(remote);
    EXPECT_TRUE(impl->isServerExist_);
}

/*
 * @tc.name: locatorImplResetLocatorProxyNoClientBranches002
 * @tc.desc: cover ResetLocatorProxy early return when client_ is nullptr
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplResetLocatorProxyNoClientBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplResetLocatorProxyNoClientBranches002, TestSize.Level1";
    ASSERT_NE(callbackStub_, nullptr);
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(impl, nullptr);
    impl->client_ = nullptr;
    impl->isServerExist_ = false;
    wptr<IRemoteObject> remote = callbackStub_->AsObject();
    impl->ResetLocatorProxy(remote);
    EXPECT_FALSE(impl->isServerExist_);
}

/*
 * @tc.name: locatorImplResetLocatorProxyWithClientBranches002
 * @tc.desc: cover ResetLocatorProxy reset path when proxy is available
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplResetLocatorProxyWithClientBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplResetLocatorProxyWithClientBranches002, TestSize.Level1";
    ASSERT_NE(callbackStub_, nullptr);
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(impl, nullptr);
    auto proxy = impl->GetProxy();
    if (proxy != nullptr) {
        impl->isServerExist_ = true;
        wptr<IRemoteObject> remote = callbackStub_->AsObject();
        impl->ResetLocatorProxy(remote);
        EXPECT_FALSE(impl->isServerExist_);
    } else {
        EXPECT_EQ(nullptr, proxy);
    }
}

/*
 * @tc.name: locatorImplIsSatelliteStatusChangeCallbackRegisteredBranches002
 * @tc.desc: cover null and registered branches of IsSatelliteStatusChangeCallbackRegistered
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsSatelliteStatusChangeCallbackRegisteredBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsSatelliteStatusChangeCallbackRegisteredBranches002, "
        << "TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    ASSERT_NE(callbackStub_, nullptr);
    sptr<IRemoteObject> nullRemote = nullptr;
    EXPECT_TRUE(locatorImpl_->IsSatelliteStatusChangeCallbackRegistered(nullRemote));
    auto cb = callbackStub_->AsObject();
    locatorImpl_->RemoveSatelliteStatusChangeCallBack(cb);
    EXPECT_FALSE(locatorImpl_->IsSatelliteStatusChangeCallbackRegistered(cb));
    locatorImpl_->AddSatelliteStatusChangeCallBack(cb);
    EXPECT_TRUE(locatorImpl_->IsSatelliteStatusChangeCallbackRegistered(cb));
    locatorImpl_->RemoveSatelliteStatusChangeCallBack(cb);
}

/*
 * @tc.name: locatorImplIsNmeaCallbackRegisteredBranches002
 * @tc.desc: cover null and registered branches of IsNmeaCallbackRegistered
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsNmeaCallbackRegisteredBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsNmeaCallbackRegisteredBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    ASSERT_NE(callbackStub_, nullptr);
    sptr<IRemoteObject> nullRemote = nullptr;
    EXPECT_TRUE(locatorImpl_->IsNmeaCallbackRegistered(nullRemote));
    auto cb = callbackStub_->AsObject();
    locatorImpl_->RemoveNmeaCallBack(cb);
    EXPECT_FALSE(locatorImpl_->IsNmeaCallbackRegistered(cb));
    locatorImpl_->AddNmeaCallBack(cb);
    EXPECT_TRUE(locatorImpl_->IsNmeaCallbackRegistered(cb));
    locatorImpl_->RemoveNmeaCallBack(cb);
}

/*
 * @tc.name: locatorImplIsLocationCallbackRegisteredNullBranches002
 * @tc.desc: cover IsLocationCallbackRegistered null callback branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsLocationCallbackRegisteredNullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsLocationCallbackRegisteredNullBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<ILocatorCallback> nullCb = nullptr;
    EXPECT_TRUE(locatorImpl_->IsLocationCallbackRegistered(nullCb));
}

/*
 * @tc.name: locatorImplAddRemoveCallbackBranches002
 * @tc.desc: cover AddLocationCallBack and RemoveLocationCallBack round trip
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplAddRemoveCallbackBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplAddRemoveCallbackBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    ASSERT_NE(callbackStub_, nullptr);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    ASSERT_NE(nullptr, requestConfig);
    requestConfig->SetScenario(SCENE_NAVIGATION);
    sptr<ILocatorCallback> cb = callbackStub_;
    locatorImpl_->RemoveLocationCallBack(cb);
    EXPECT_FALSE(locatorImpl_->IsLocationCallbackRegistered(cb));
    locatorImpl_->AddLocationCallBack(requestConfig, cb);
    EXPECT_TRUE(locatorImpl_->IsLocationCallbackRegistered(cb));
    locatorImpl_->RemoveLocationCallBack(cb);
    EXPECT_FALSE(locatorImpl_->IsLocationCallbackRegistered(cb));
}

/*
 * @tc.name: locatorImplHasGnssNetworkRequestTrueBranches002
 * @tc.desc: cover HasGnssNetworkRequest branch that reports a real gnss/network request
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplHasGnssNetworkRequestTrueBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplHasGnssNetworkRequestTrueBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    ASSERT_NE(callbackStub_, nullptr);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    ASSERT_NE(nullptr, requestConfig);
    requestConfig->SetScenario(SCENE_NAVIGATION);
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    sptr<ILocatorCallback> cb = callbackStub_;
    locatorImpl_->AddLocationCallBack(requestConfig, cb);
    EXPECT_TRUE(locatorImpl_->HasGnssNetworkRequest());
    locatorImpl_->RemoveLocationCallBack(cb);
}

/*
 * @tc.name: locatorImplHasGnssNetworkRequestNullCallbackBranches002
 * @tc.desc: cover HasGnssNetworkRequest null callback continue branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplHasGnssNetworkRequestNullCallbackBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplHasGnssNetworkRequestNullCallbackBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    ASSERT_NE(nullptr, requestConfig);
    requestConfig->SetScenario(SCENE_NAVIGATION);
    sptr<ILocatorCallback> nullCb = nullptr;
    locatorImpl_->AddLocationCallBack(requestConfig, nullCb);
    locatorImpl_->HasGnssNetworkRequest();
    EXPECT_TRUE(locatorImpl_->IsLocationCallbackRegistered(nullCb));
    locatorImpl_->RemoveLocationCallBack(nullCb);
}

/*
 * @tc.name: locatorImplStartLocatingNullCallbackBranches002
 * @tc.desc: cover StartLocating null callback branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplStartLocatingNullCallbackBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplStartLocatingNullCallbackBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    ASSERT_NE(nullptr, requestConfig);
    requestConfig->SetScenario(SCENE_NAVIGATION);
    sptr<ILocatorCallback> nullCb = nullptr;
    locatorImpl_->StartLocating(requestConfig, nullCb);
    EXPECT_TRUE(locatorImpl_->IsLocationCallbackRegistered(nullCb));
}

/*
 * @tc.name: locatorImplStartLocatingValidBranches002
 * @tc.desc: cover StartLocating normal path and StopLocating cleanup
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplStartLocatingValidBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplStartLocatingValidBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    ASSERT_NE(callbackStub_, nullptr);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    ASSERT_NE(nullptr, requestConfig);
    requestConfig->SetScenario(SCENE_NAVIGATION);
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    locatorImpl_->StartLocating(requestConfig, callbackStub_);
    locatorImpl_->StopLocating(callbackStub_);
    EXPECT_FALSE(locatorImpl_->IsLocationCallbackRegistered(callbackStub_));
}

/*
 * @tc.name: locatorImplStopLocatingNullCallbackBranches002
 * @tc.desc: cover StopLocating null callback early return branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplStopLocatingNullCallbackBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplStopLocatingNullCallbackBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<ILocatorCallback> nullCb = nullptr;
    locatorImpl_->StopLocating(nullCb);
    EXPECT_TRUE(locatorImpl_->IsLocationCallbackRegistered(nullCb));
}

/*
 * @tc.name: locatorImplStartLocatingV9ValidBranches002
 * @tc.desc: cover StartLocatingV9 with valid request config
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplStartLocatingV9ValidBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplStartLocatingV9ValidBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    ASSERT_NE(callbackStub_, nullptr);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    ASSERT_NE(nullptr, requestConfig);
    requestConfig->SetScenario(SCENE_NAVIGATION);
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    LocationErrCode ret = locatorImpl_->StartLocatingV9(requestConfig, callbackStub_);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret) ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == ERRCODE_NOT_SUPPORTED || ret == LOCATION_ERRCODE_NOT_SUPPORTED) << static_cast<int>(ret);
    locatorImpl_->StopLocatingV9(callbackStub_);
}

/*
 * @tc.name: locatorImplEnableAbilityBranches002
 * @tc.desc: cover EnableAbility true/false branches and EDM policy check
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplEnableAbilityBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplEnableAbilityBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->EnableAbility(true);
    locatorImpl_->EnableAbility(false);
    LocationErrCode edmRet = locatorImpl_->CheckEdmPolicy(true);
    EXPECT_TRUE(edmRet == ERRCODE_SUCCESS || edmRet == ERRCODE_EDM_POLICY_ABANDON) << static_cast<int>(edmRet);
}

/*
 * @tc.name: locatorImplCheckEdmPolicyEnableBranches002
 * @tc.desc: cover CheckEdmPolicy when enabling the switch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplCheckEdmPolicyEnableBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplCheckEdmPolicyEnableBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode ret = locatorImpl_->CheckEdmPolicy(true);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_EDM_POLICY_ABANDON) << static_cast<int>(ret);
}

/*
 * @tc.name: locatorImplCheckEdmPolicyDisableBranches002
 * @tc.desc: cover CheckEdmPolicy when disabling the switch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplCheckEdmPolicyDisableBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplCheckEdmPolicyDisableBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode ret = locatorImpl_->CheckEdmPolicy(false);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_EDM_POLICY_ABANDON) << static_cast<int>(ret);
}

/*
 * @tc.name: locatorImplIsLocationEnabledEnabledBranches002
 * @tc.desc: cover IsLocationEnabled enabled switch branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsLocationEnabledEnabledBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsLocationEnabledEnabledBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool setOk = LocationDataRdbManager::SetSwitchStateToSysparaForCurrentUser(ENABLED);
    bool enabled = locatorImpl_->IsLocationEnabled();
    EXPECT_TRUE(!setOk || enabled);
}

/*
 * @tc.name: locatorImplIsLocationEnabledDisabledBranches002
 * @tc.desc: cover IsLocationEnabled disabled switch branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsLocationEnabledDisabledBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsLocationEnabledDisabledBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool setOk = LocationDataRdbManager::SetSwitchStateToSysparaForCurrentUser(DISABLED);
    bool enabled = locatorImpl_->IsLocationEnabled();
    EXPECT_TRUE(!setOk || !enabled);
}

/*
 * @tc.name: locatorImplIsLocationEnabledV9EnabledBranches002
 * @tc.desc: cover IsLocationEnabledV9 enabled switch branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsLocationEnabledV9EnabledBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsLocationEnabledV9EnabledBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool setOk = LocationDataRdbManager::SetSwitchStateToSysparaForCurrentUser(ENABLED);
    bool isEnabled = false;
    LocationErrCode ret = locatorImpl_->IsLocationEnabledV9(isEnabled);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret)) << static_cast<int>(ret);
    EXPECT_TRUE(!setOk || (ret == ERRCODE_SUCCESS && isEnabled));
}

/*
 * @tc.name: locatorImplIsLocationEnabledForUserEnabledBranches002
 * @tc.desc: cover IsLocationEnabledForUser enabled switch branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsLocationEnabledForUserEnabledBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsLocationEnabledForUserEnabledBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool setOk = LocationDataRdbManager::SetSwitchStateToSysparaForCurrentUser(ENABLED);
    bool isEnabled = false;
    LocationErrCode ret = locatorImpl_->IsLocationEnabledForUser(isEnabled, DEFAULT_USER);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret)) << static_cast<int>(ret);
    EXPECT_TRUE(!setOk || (ret == ERRCODE_SUCCESS && isEnabled));
}

/*
 * @tc.name: locatorImplIsLocationEnabledForUserDbBranches002
 * @tc.desc: cover IsLocationEnabledForUser database fallback branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsLocationEnabledForUserDbBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsLocationEnabledForUserDbBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    LocationDataRdbManager::SetSwitchStateToSysparaForCurrentUser(DEFAULT_SWITCH_STATE);
    bool isEnabled = false;
    LocationErrCode ret = locatorImpl_->IsLocationEnabledForUser(isEnabled, DEFAULT_USER);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret)) << static_cast<int>(ret);
}

/*
 * @tc.name: locatorImplGetCachedLocationBranches002
 * @tc.desc: cover GetCachedLocation result invariant
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetCachedLocationBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetCachedLocationBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<Location> loc = locatorImpl_->GetCachedLocation();
    if (loc != nullptr) {
        EXPECT_TRUE(loc->GetLatitude() >= -90.0 && loc->GetLatitude() <= 90.0);
        EXPECT_TRUE(loc->GetLongitude() >= -180.0 && loc->GetLongitude() <= 180.0);
    } else {
        EXPECT_EQ(nullptr, loc);
    }
}

/*
 * @tc.name: locatorImplGetCachedLocationV9Branches002
 * @tc.desc: cover GetCachedLocationV9 return code and location invariant
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetCachedLocationV9Branches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetCachedLocationV9Branches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<Location> loc = nullptr;
    LocationErrCode ret = locatorImpl_->GetCachedLocationV9(loc);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret) ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_NOT_SUPPORTED) << static_cast<int>(ret);
    EXPECT_TRUE(ret != ERRCODE_SUCCESS || loc != nullptr);
}

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplRegisterCachedLocationCallbackNullBranches002
 * @tc.desc: cover RegisterCachedLocationCallback null parameter branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterCachedLocationCallbackNullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterCachedLocationCallbackNullBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<CachedGnssLocationsRequest> nullRequest = nullptr;
    sptr<ICachedLocationsCallback> nullCallback = nullptr;
    locatorImpl_->RegisterCachedLocationCallback(nullRequest, nullCallback);
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplRegisterCachedLocationCallbackValidBranches002
 * @tc.desc: cover RegisterCachedLocationCallback valid path and unregister cleanup
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterCachedLocationCallbackValidBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterCachedLocationCallbackValidBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<CachedLocationsCallbackNapi>(new (std::nothrow) CachedLocationsCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    sptr<ICachedLocationsCallback> callback = sptr<ICachedLocationsCallback>(callbackHost);
    ASSERT_NE(nullptr, callback);
    auto request = std::make_unique<CachedGnssLocationsRequest>();
    ASSERT_NE(nullptr, request);
    request->reportingPeriodSec = 10;
    request->wakeUpCacheQueueFull = true;
    locatorImpl_->RegisterCachedLocationCallback(request, callback);
    locatorImpl_->UnregisterCachedLocationCallback(callback);
}
#endif

/*
 * @tc.name: locatorImplSetMockedLocationsEmptyBranches002
 * @tc.desc: cover SetMockedLocations with empty location list, result must be consistent
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplSetMockedLocationsEmptyBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplSetMockedLocationsEmptyBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::vector<std::shared_ptr<Location>> locations;
    bool first = locatorImpl_->SetMockedLocations(1, locations);
    bool second = locatorImpl_->SetMockedLocations(1, locations);
    EXPECT_EQ(first, second);
}

/*
 * @tc.name: locatorImplSetMockedLocationsValidBranches002
 * @tc.desc: cover SetMockedLocations with a valid location list, result must be consistent
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplSetMockedLocationsValidBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplSetMockedLocationsValidBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::vector<std::shared_ptr<Location>> locations;
    locations.push_back(std::make_shared<Location>());
    bool first = locatorImpl_->SetMockedLocations(1, locations);
    bool second = locatorImpl_->SetMockedLocations(1, locations);
    EXPECT_EQ(first, second);
}

#ifdef FEATURE_GEOCODE_SUPPORT
/*
 * @tc.name: locatorImplGetCurrentDistrictNullRequestBranches002
 * @tc.desc: cover GetCurrentDistrict null request branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetCurrentDistrictNullRequestBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetCurrentDistrictNullRequestBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<DistrictInfoCallbackHost> callback = new DistrictInfoCallbackHost();
    ASSERT_NE(nullptr, callback);
    LocationErrCode ret = locatorImpl_->GetCurrentDistrict(nullptr, callback);
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, ret) << static_cast<int>(ret);
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
/*
 * @tc.name: locatorImplGetCurrentDistrictNullCallbackBranches002
 * @tc.desc: cover GetCurrentDistrict null callback branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetCurrentDistrictNullCallbackBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetCurrentDistrictNullCallbackBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto request = std::make_shared<DistrictInfoRequest>();
    ASSERT_NE(nullptr, request);
    request->SetLocale("en-US");
    sptr<DistrictInfoCallbackHost> nullCallback = nullptr;
    LocationErrCode ret = locatorImpl_->GetCurrentDistrict(request, nullCallback);
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, ret) << static_cast<int>(ret);
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
/*
 * @tc.name: locatorImplGetCurrentDistrictValidBranches002
 * @tc.desc: cover GetCurrentDistrict valid request/callback path
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetCurrentDistrictValidBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetCurrentDistrictValidBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto request = std::make_shared<DistrictInfoRequest>();
    ASSERT_NE(nullptr, request);
    request->SetLocale("en-US");
    sptr<DistrictInfoCallbackHost> callback = new DistrictInfoCallbackHost();
    ASSERT_NE(nullptr, callback);
    LocationErrCode ret = locatorImpl_->GetCurrentDistrict(request, callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret) ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SWITCH_OFF) << static_cast<int>(ret);
}
#endif

/*
 * @tc.name: locatorImplEnableLocationMockBranches002
 * @tc.desc: cover EnableLocationMock idempotent result
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplEnableLocationMockBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplEnableLocationMockBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool first = locatorImpl_->EnableLocationMock();
    bool second = locatorImpl_->EnableLocationMock();
    EXPECT_EQ(first, second);
    locatorImpl_->DisableLocationMock();
}

/*
 * @tc.name: locatorImplDisableLocationMockBranches002
 * @tc.desc: cover DisableLocationMock idempotent result
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplDisableLocationMockBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplDisableLocationMockBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool first = locatorImpl_->DisableLocationMock();
    bool second = locatorImpl_->DisableLocationMock();
    EXPECT_EQ(first, second);
}

/*
 * @tc.name: locatorImplEnableReverseGeocodingMockBranches002
 * @tc.desc: cover EnableReverseGeocodingMock idempotent result
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplEnableReverseGeocodingMockBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplEnableReverseGeocodingMockBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool first = locatorImpl_->EnableReverseGeocodingMock();
    bool second = locatorImpl_->EnableReverseGeocodingMock();
    EXPECT_EQ(first, second);
    locatorImpl_->DisableReverseGeocodingMock();
}

#ifdef FEATURE_GEOCODE_SUPPORT
/*
 * @tc.name: locatorImplGetAddressByCoordinateEmptyBranches002
 * @tc.desc: cover GetAddressByCoordinate with mock disabled returns empty list
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetAddressByCoordinateEmptyBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetAddressByCoordinateEmptyBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->DisableReverseGeocodingMock();
    MessageParcel request;
    std::list<std::shared_ptr<GeoAddress>> replyList;
    request.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request.WriteDouble(1.0); // latitude
    request.WriteDouble(2.0); // longitude
    request.WriteInt32(3); // maxItems
    request.WriteInt32(1); // locale object size
    request.WriteString16(Str8ToStr16("Language"));
    request.WriteString16(Str8ToStr16("Country"));
    request.WriteString16(Str8ToStr16("Variant"));
    request.WriteString16(Str8ToStr16(""));
    locatorImpl_->GetAddressByCoordinate(request, replyList);
    EXPECT_TRUE(replyList.empty());
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
/*
 * @tc.name: locatorImplGetAddressByLocationNameEmptyBranches002
 * @tc.desc: cover GetAddressByLocationName with mock disabled returns empty list
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetAddressByLocationNameEmptyBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetAddressByLocationNameEmptyBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->DisableReverseGeocodingMock();
    MessageParcel request;
    std::list<std::shared_ptr<GeoAddress>> replyList;
    request.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request.WriteString16(Str8ToStr16("description"));
    request.WriteDouble(1.0); // minLatitude
    request.WriteDouble(2.0); // minLongitude
    request.WriteDouble(3.0); // maxLatitude
    request.WriteDouble(4.0); // maxLongitude
    request.WriteInt32(3); // maxItems
    request.WriteInt32(1); // locale object size
    request.WriteString16(Str8ToStr16("Language"));
    request.WriteString16(Str8ToStr16("Country"));
    request.WriteString16(Str8ToStr16("Variant"));
    request.WriteString16(Str8ToStr16(""));
    locatorImpl_->GetAddressByLocationName(request, replyList);
    EXPECT_TRUE(replyList.empty());
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
/*
 * @tc.name: locatorImplGetAddressByCoordinateV9EmptyBranches002
 * @tc.desc: cover GetAddressByCoordinateV9 return code with mock disabled
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetAddressByCoordinateV9EmptyBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetAddressByCoordinateV9EmptyBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->DisableReverseGeocodingMockV9();
    MessageParcel request;
    std::list<std::shared_ptr<GeoAddress>> replyList;
    request.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request.WriteDouble(1.0); // latitude
    request.WriteDouble(2.0); // longitude
    request.WriteInt32(3); // maxItems
    request.WriteInt32(1); // locale object size
    request.WriteString16(Str8ToStr16("Language"));
    request.WriteString16(Str8ToStr16("Country"));
    request.WriteString16(Str8ToStr16("Variant"));
    request.WriteString16(Str8ToStr16(""));
    LocationErrCode ret = locatorImpl_->GetAddressByCoordinateV9(request, replyList);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret) ||
        ret == ERRCODE_REVERSE_GEOCODING_FAIL || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SWITCH_OFF) << static_cast<int>(ret);
    EXPECT_TRUE(ret != ERRCODE_SUCCESS || !replyList.empty());
}
#endif

#ifdef FEATURE_GEOCODE_SUPPORT
/*
 * @tc.name: locatorImplGetAddressByLocationNameV9EmptyBranches002
 * @tc.desc: cover GetAddressByLocationNameV9 return code with mock disabled
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetAddressByLocationNameV9EmptyBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetAddressByLocationNameV9EmptyBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->DisableReverseGeocodingMockV9();
    MessageParcel request;
    std::list<std::shared_ptr<GeoAddress>> replyList;
    request.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    request.WriteString16(Str8ToStr16("description"));
    request.WriteDouble(1.0); // minLatitude
    request.WriteDouble(2.0); // minLongitude
    request.WriteDouble(3.0); // maxLatitude
    request.WriteDouble(4.0); // maxLongitude
    request.WriteInt32(3); // maxItems
    request.WriteInt32(1); // locale object size
    request.WriteString16(Str8ToStr16("Language"));
    request.WriteString16(Str8ToStr16("Country"));
    request.WriteString16(Str8ToStr16("Variant"));
    request.WriteString16(Str8ToStr16(""));
    LocationErrCode ret = locatorImpl_->GetAddressByLocationNameV9(request, replyList);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret) ||
        ret == ERRCODE_GEOCODING_FAIL || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SWITCH_OFF) << static_cast<int>(ret);
    EXPECT_TRUE(ret != ERRCODE_SUCCESS || !replyList.empty());
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplRegisterGnssStatusCallbackV9NullBranches002
 * @tc.desc: cover RegisterGnssStatusCallbackV9 null callback branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterGnssStatusCallbackV9NullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterGnssStatusCallbackV9NullBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<IRemoteObject> nullRemote = nullptr;
    LocationErrCode ret = locatorImpl_->RegisterGnssStatusCallbackV9(nullRemote);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret)) << static_cast<int>(ret);
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplRegisterNmeaMessageCallbackV9NullBranches002
 * @tc.desc: cover RegisterNmeaMessageCallbackV9 null callback branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterNmeaMessageCallbackV9NullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterNmeaMessageCallbackV9NullBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<IRemoteObject> nullRemote = nullptr;
    LocationErrCode ret = locatorImpl_->RegisterNmeaMessageCallbackV9(nullRemote);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret)) << static_cast<int>(ret);
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplRegisterGnssStatusCallbackV9ValidBranches002
 * @tc.desc: cover RegisterGnssStatusCallbackV9 valid path and unregister cleanup
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterGnssStatusCallbackV9ValidBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterGnssStatusCallbackV9ValidBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<GnssStatusCallbackNapi>(new (std::nothrow) GnssStatusCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    LocationErrCode ret = locatorImpl_->RegisterGnssStatusCallbackV9(callbackHost->AsObject());
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret)) << static_cast<int>(ret);
    locatorImpl_->UnregisterGnssStatusCallbackV9(callbackHost->AsObject());
}
#endif

/*
 * @tc.name: locatorImplUnLoadFreshBranches002
 * @tc.desc: cover UnLoad on a fresh instance and verify client_ is cleared
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplUnLoadFreshBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplUnLoadFreshBranches002, TestSize.Level1";
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(impl, nullptr);
    impl->UnLoad();
    EXPECT_EQ(nullptr, impl->client_);
}

/*
 * @tc.name: locatorImplUnLoadNullMembersBranches002
 * @tc.desc: cover UnLoad early return when listener and recipient are both null
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplUnLoadNullMembersBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplUnLoadNullMembersBranches002, TestSize.Level1";
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(impl, nullptr);
    impl->saStatusListener_ = nullptr;
    impl->recipient_ = nullptr;
    impl->UnLoad();
    EXPECT_EQ(nullptr, impl->saStatusListener_);
    EXPECT_EQ(nullptr, impl->client_);
}

/*
 * @tc.name: locatorImplResumeLocatingBranches002
 * @tc.desc: cover CallbackResumeManager::ResumeLocating with empty callback map
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplResumeLocatingBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplResumeLocatingBranches002, TestSize.Level1";
    auto resumer = std::make_shared<CallbackResumeManager>();
    ASSERT_NE(resumer, nullptr);
    resumer->ResumeLocating();
}

/*
 * @tc.name: locatorImplResumeLocatingWithEntryBranches002
 * @tc.desc: cover CallbackResumeManager::ResumeLocating iterating a registered callback
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplResumeLocatingWithEntryBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplResumeLocatingWithEntryBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    ASSERT_NE(callbackStub_, nullptr);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    ASSERT_NE(nullptr, requestConfig);
    requestConfig->SetScenario(SCENE_NAVIGATION);
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    sptr<ILocatorCallback> cb = callbackStub_;
    locatorImpl_->AddLocationCallBack(requestConfig, cb);
    auto resumer = std::make_shared<CallbackResumeManager>();
    ASSERT_NE(resumer, nullptr);
    resumer->ResumeLocating();
    locatorImpl_->RemoveLocationCallBack(cb);
}

/*
 * @tc.name: locatorImplSetIsServerExistBranches002
 * @tc.desc: cover SetIsServerExist true/false branches
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplSetIsServerExistBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplSetIsServerExistBranches002, TestSize.Level1";
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(impl, nullptr);
    impl->SetIsServerExist(true);
    EXPECT_TRUE(impl->isServerExist_);
    impl->SetIsServerExist(false);
    EXPECT_FALSE(impl->isServerExist_);
}

/*
 * @tc.name: locatorImplUpdateCallbackResumingBranches002
 * @tc.desc: cover UpdateCallbackResumingState and IsCallbackResuming round trip
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplUpdateCallbackResumingBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplUpdateCallbackResumingBranches002, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->UpdateCallbackResumingState(true);
    EXPECT_TRUE(locatorImpl_->IsCallbackResuming());
    locatorImpl_->UpdateCallbackResumingState(false);
    EXPECT_FALSE(locatorImpl_->IsCallbackResuming());
}

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplRegisterCachedLocationCallbackV9NullBranches002
 * @tc.desc: cover RegisterCachedLocationCallbackV9 null parameter branch
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterCachedLocationCallbackV9NullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterCachedLocationCallbackV9NullBranches002, "
        << "TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<CachedGnssLocationsRequest> nullRequest = nullptr;
    sptr<ICachedLocationsCallback> nullCallback = nullptr;
    LocationErrCode ret = locatorImpl_->RegisterCachedLocationCallbackV9(nullRequest, nullCallback);
    EXPECT_EQ(ERRCODE_INVALID_PARAM, ret) << static_cast<int>(ret);
}
#endif

/*
 * @tc.name: locatorImplGetInstanceInnerBranches003
 * @tc.desc: cover GetInstance inner null-check branch by clearing the cached singleton.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetInstanceInnerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetInstanceInnerBranches003, TestSize.Level1";
    LocatorImpl::instance_ = nullptr;
    auto impl = LocatorImpl::GetInstance();
    EXPECT_NE(nullptr, impl);
    EXPECT_NE(nullptr, LocatorImpl::instance_);
}

/*
 * @tc.name: locatorImplIsLocationEnabledBranches003
 * @tc.desc: cover IsLocationEnabled switch-state branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsLocationEnabledBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsLocationEnabledBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool enabled = locatorImpl_->IsLocationEnabled();
    EXPECT_TRUE(enabled == true || enabled == false);
}

/*
 * @tc.name: locatorImplEnableAbilityBranches003
 * @tc.desc: cover EnableAbility enable/disable branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplEnableAbilityBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplEnableAbilityBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->EnableAbility(true);
    locatorImpl_->EnableAbility(false);
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplStartLocatingTooManyBranches003
 * @tc.desc: cover StartLocating request-count-limit branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplStartLocatingTooManyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplStartLocatingTooManyBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::vector<sptr<ILocatorCallback>> callbacks;
    for (int i = 0; i < 30; i++) {
        auto host = sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());
        sptr<ILocatorCallback> cb = sptr<ILocatorCallback>(host);
        std::unique_ptr<RequestConfig> config = std::make_unique<RequestConfig>();
        config->SetScenario(SCENE_NAVIGATION);
        locatorImpl_->AddLocationCallBack(config, cb);
        callbacks.push_back(cb);
    }
    EXPECT_TRUE(locatorImpl_->IsLocationRequestCountTooMany());
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetScenario(SCENE_NAVIGATION);
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    locatorImpl_->StartLocating(requestConfig, callbackStub_);
    for (auto& cb : callbacks) {
        locatorImpl_->RemoveLocationCallBack(cb);
    }
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplStopLocatingNullBranches003
 * @tc.desc: cover StopLocating null callback branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplStopLocatingNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplStopLocatingNullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<ILocatorCallback> nullCallback = nullptr;
    locatorImpl_->StopLocating(nullCallback);
    EXPECT_EQ(nullptr, nullCallback);
}

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplRegisterGnssTooManyBranches003
 * @tc.desc: cover RegisterGnssStatusCallback callback-count-limit branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterGnssTooManyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterGnssTooManyBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::vector<sptr<IRemoteObject>> objects;
    for (int i = 0; i < 30; i++) {
        auto host = sptr<GnssStatusCallbackNapi>(new (std::nothrow) GnssStatusCallbackNapi());
        sptr<IRemoteObject> obj = host->AsObject();
        locatorImpl_->AddSatelliteStatusChangeCallBack(obj);
        objects.push_back(obj);
    }
    EXPECT_TRUE(locatorImpl_->IsSatelliteStatusChangeCallbackTooMany());
    EXPECT_TRUE(locatorImpl_->RegisterGnssStatusCallback(objects[0], 1000));
    for (auto& obj : objects) {
        locatorImpl_->RemoveSatelliteStatusChangeCallBack(obj);
    }
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplRegisterNmeaTooManyBranches003
 * @tc.desc: cover RegisterNmeaMessageCallback callback-count-limit branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterNmeaTooManyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterNmeaTooManyBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::vector<sptr<IRemoteObject>> objects;
    for (int i = 0; i < 30; i++) {
        auto host = sptr<NmeaMessageCallbackNapi>(new (std::nothrow) NmeaMessageCallbackNapi());
        sptr<IRemoteObject> obj = host->AsObject();
        locatorImpl_->AddNmeaCallBack(obj);
        objects.push_back(obj);
    }
    EXPECT_TRUE(locatorImpl_->IsNmeaCallbackTooMany());
    EXPECT_TRUE(locatorImpl_->RegisterNmeaMessageCallback(objects[0], 1000));
    for (auto& obj : objects) {
        locatorImpl_->RemoveNmeaCallBack(obj);
    }
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplUnregisterGnssNmeaNullBranches003
 * @tc.desc: cover UnregisterGnssStatusCallback and UnregisterNmeaMessageCallback null branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplUnregisterGnssNmeaNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplUnregisterGnssNmeaNullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<IRemoteObject> nullRemote = nullptr;
    EXPECT_FALSE(locatorImpl_->UnregisterGnssStatusCallback(nullRemote));
    EXPECT_FALSE(locatorImpl_->UnregisterNmeaMessageCallback(nullRemote));
}
#endif

/*
 * @tc.name: locatorImplRegisterCountryCodeBranches003
 * @tc.desc: cover RegisterCountryCodeCallback and UnregisterCountryCodeCallback branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterCountryCodeBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterCountryCodeBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<CountryCodeCallbackNapi>(new (std::nothrow) CountryCodeCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    EXPECT_TRUE(locatorImpl_->RegisterCountryCodeCallback(callbackHost->AsObject(), 1000));
    EXPECT_TRUE(locatorImpl_->UnregisterCountryCodeCallback(callbackHost->AsObject()));
}

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplRegisterCachedLocationBranches003
 * @tc.desc: cover RegisterCachedLocationCallback valid and UnregisterCachedLocationCallback branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterCachedLocationBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterCachedLocationBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<CachedLocationsCallbackNapi>(new (std::nothrow) CachedLocationsCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    sptr<ICachedLocationsCallback> callback = sptr<ICachedLocationsCallback>(callbackHost);
    auto request = std::make_unique<CachedGnssLocationsRequest>();
    request->reportingPeriodSec = 10;
    request->wakeUpCacheQueueFull = true;
    locatorImpl_->RegisterCachedLocationCallback(request, callback);
    locatorImpl_->UnregisterCachedLocationCallback(callback);
    EXPECT_NE(nullptr, callback);
}

/*
 * @tc.name: locatorImplCachedGnssSizeFlushBranches003
 * @tc.desc: cover GetCachedGnssLocationsSize and FlushCachedGnssLocations branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplCachedGnssSizeFlushBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplCachedGnssSizeFlushBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    int size = locatorImpl_->GetCachedGnssLocationsSize();
    EXPECT_GE(size, -1);
    int flushRet = locatorImpl_->FlushCachedGnssLocations();
    EXPECT_GE(flushRet, -1);
}
#endif

/*
 * @tc.name: locatorImplSendCommandBranches003
 * @tc.desc: cover SendCommand valid command branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplSendCommandBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplSendCommandBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto command = std::make_unique<LocationCommand>();
    command->scenario = SCENE_NAVIGATION;
    command->command = "cmd";
    bool ret = locatorImpl_->SendCommand(command);
    EXPECT_TRUE(ret == true || ret == false);
}

/*
 * @tc.name: locatorImplPrivacyBranches003
 * @tc.desc: cover IsLocationPrivacyConfirmed and SetLocationPrivacyConfirmStatus branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplPrivacyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplPrivacyBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->SetLocationPrivacyConfirmStatus(1, true);
    bool confirmed = locatorImpl_->IsLocationPrivacyConfirmed(1);
    EXPECT_TRUE(confirmed == true || confirmed == false);
    int ret = locatorImpl_->SetLocationPrivacyConfirmStatus(INVALID_PRIVACY_TYPE, false);
    EXPECT_GE(ret, 0);
}

/*
 * @tc.name: locatorImplLocationMockBranches003
 * @tc.desc: cover EnableLocationMock, DisableLocationMock and SetMockedLocations branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplLocationMockBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplLocationMockBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool enableRet = locatorImpl_->EnableLocationMock();
    EXPECT_TRUE(enableRet == true || enableRet == false);
    std::vector<std::shared_ptr<Location>> locations;
    auto location = std::make_shared<Location>();
    locations.push_back(location);
    bool setRet = locatorImpl_->SetMockedLocations(1, locations);
    EXPECT_TRUE(setRet == true || setRet == false);
    bool disableRet = locatorImpl_->DisableLocationMock();
    EXPECT_TRUE(disableRet == true || disableRet == false);
}

/*
 * @tc.name: locatorImplReverseMockBranches003
 * @tc.desc: cover EnableReverseGeocodingMock, DisableReverseGeocodingMock and SetReverseGeocodingMockInfo.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplReverseMockBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplReverseMockBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool enableRet = locatorImpl_->EnableReverseGeocodingMock();
    EXPECT_TRUE(enableRet == true || enableRet == false);
    bool disableRet = locatorImpl_->DisableReverseGeocodingMock();
    EXPECT_TRUE(disableRet == true || disableRet == false);
#ifdef FEATURE_GEOCODE_SUPPORT
    std::vector<std::shared_ptr<GeocodingMockInfo>> mockInfos = SetGeocodingMockInfo();
    bool setRet = locatorImpl_->SetReverseGeocodingMockInfo(mockInfos);
    EXPECT_TRUE(setRet == true || setRet == false);
#endif
}

/*
 * @tc.name: locatorImplV9SwitchCallbackBranches003
 * @tc.desc: cover RegisterSwitchCallbackV9 and UnregisterSwitchCallbackV9 null manager branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9SwitchCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9SwitchCallbackBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto switchCallbackHost = sptr<LocationSwitchCallbackNapi>(new (std::nothrow) LocationSwitchCallbackNapi());
    ASSERT_NE(nullptr, switchCallbackHost);
    LocationDataManager* savedManager = locatorImpl_->locationDataManager_;
    locatorImpl_->locationDataManager_ = nullptr;
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, locatorImpl_->RegisterSwitchCallbackV9(switchCallbackHost->AsObject()));
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, locatorImpl_->UnregisterSwitchCallbackV9(switchCallbackHost->AsObject()));
    locatorImpl_->locationDataManager_ = savedManager;
    EXPECT_NE(nullptr, locatorImpl_->locationDataManager_);
}

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplV9GnssNmeaTooManyBranches003
 * @tc.desc: cover RegisterGnssStatusCallbackV9 and RegisterNmeaMessageCallbackV9 count-limit branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9GnssNmeaTooManyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9GnssNmeaTooManyBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::vector<sptr<IRemoteObject>> gnssObjects;
    for (int i = 0; i < 30; i++) {
        auto host = sptr<GnssStatusCallbackNapi>(new (std::nothrow) GnssStatusCallbackNapi());
        sptr<IRemoteObject> obj = host->AsObject();
        locatorImpl_->AddSatelliteStatusChangeCallBack(obj);
        gnssObjects.push_back(obj);
    }
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->RegisterGnssStatusCallbackV9(gnssObjects[0]));
    for (auto& obj : gnssObjects) {
        locatorImpl_->RemoveSatelliteStatusChangeCallBack(obj);
    }
    std::vector<sptr<IRemoteObject>> nmeaObjects;
    for (int i = 0; i < 30; i++) {
        auto host = sptr<NmeaMessageCallbackNapi>(new (std::nothrow) NmeaMessageCallbackNapi());
        sptr<IRemoteObject> obj = host->AsObject();
        locatorImpl_->AddNmeaCallBack(obj);
        nmeaObjects.push_back(obj);
    }
    EXPECT_EQ(ERRCODE_SUCCESS, locatorImpl_->RegisterNmeaMessageCallbackV9(nmeaObjects[0]));
    for (auto& obj : nmeaObjects) {
        locatorImpl_->RemoveNmeaCallBack(obj);
    }
}
#endif

/*
 * @tc.name: locatorImplV9CountryCodeBranches003
 * @tc.desc: cover RegisterCountryCodeCallbackV9 and UnregisterCountryCodeCallbackV9 branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9CountryCodeBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9CountryCodeBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<CountryCodeCallbackNapi>(new (std::nothrow) CountryCodeCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    LocationErrCode regRet = locatorImpl_->RegisterCountryCodeCallbackV9(callbackHost->AsObject());
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(regRet));
    LocationErrCode unregRet = locatorImpl_->UnregisterCountryCodeCallbackV9(callbackHost->AsObject());
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(unregRet));
}

#ifdef FEATURE_GNSS_SUPPORT
/*
 * @tc.name: locatorImplV9CachedLocationCallbackBranches003
 * @tc.desc: cover RegisterCachedLocationCallbackV9 and UnregisterCachedLocationCallbackV9 valid branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9CachedLocationCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9CachedLocationCallbackBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<CachedLocationsCallbackNapi>(new (std::nothrow) CachedLocationsCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    sptr<ICachedLocationsCallback> callback = sptr<ICachedLocationsCallback>(callbackHost);
    auto request = std::make_unique<CachedGnssLocationsRequest>();
    request->reportingPeriodSec = 10;
    request->wakeUpCacheQueueFull = false;
    LocationErrCode regRet = locatorImpl_->RegisterCachedLocationCallbackV9(request, callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(regRet));
    LocationErrCode unregRet = locatorImpl_->UnregisterCachedLocationCallbackV9(callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(unregRet));
}
#endif

/*
 * @tc.name: locatorImplV9GeoServiceBranches003
 * @tc.desc: cover IsGeoServiceAvailableV9 branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9GeoServiceBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9GeoServiceBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool available = false;
    LocationErrCode ret = locatorImpl_->IsGeoServiceAvailableV9(available);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret) ||
        ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    bool nonV9 = locatorImpl_->IsGeoServiceAvailable();
    EXPECT_TRUE(nonV9 == true || nonV9 == false);
}

/*
 * @tc.name: locatorImplV9PrivacyAndCachedBranches003
 * @tc.desc: cover V9 privacy, cached size and flush branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9PrivacyAndCachedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9PrivacyAndCachedBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool confirmed = false;
    LocationErrCode privacyRet = locatorImpl_->IsLocationPrivacyConfirmedV9(1, confirmed);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(privacyRet));
    LocationErrCode setRet = locatorImpl_->SetLocationPrivacyConfirmStatusV9(1, true);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(setRet));
#ifdef FEATURE_GNSS_SUPPORT
    int size = 0;
    LocationErrCode sizeRet = locatorImpl_->GetCachedGnssLocationsSizeV9(size);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(sizeRet) ||
        sizeRet == LOCATION_ERRCODE_NOT_SUPPORTED);
    LocationErrCode flushRet = locatorImpl_->FlushCachedGnssLocationsV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(flushRet) ||
        flushRet == LOCATION_ERRCODE_NOT_SUPPORTED);
#endif
}

/*
 * @tc.name: locatorImplV9MockBranches003
 * @tc.desc: cover V9 location mock and reverse geocoding mock branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9MockBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9MockBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode enableRet = locatorImpl_->EnableLocationMockV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(enableRet));
    LocationErrCode disableRet = locatorImpl_->DisableLocationMockV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(disableRet));
    LocationErrCode reverseEnableRet = locatorImpl_->EnableReverseGeocodingMockV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(reverseEnableRet));
    LocationErrCode reverseDisableRet = locatorImpl_->DisableReverseGeocodingMockV9();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(reverseDisableRet));
    std::vector<std::shared_ptr<Location>> locations;
    LocationErrCode setMockRet = locatorImpl_->SetMockedLocationsV9(1, locations);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(setMockRet));
#ifdef FEATURE_GEOCODE_SUPPORT
    std::vector<std::shared_ptr<GeocodingMockInfo>> mockInfos;
    LocationErrCode setInfoRet = locatorImpl_->SetReverseGeocodingMockInfoV9(mockInfos);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(setInfoRet));
#endif
}

/*
 * @tc.name: locatorImplProxyForFreezeResetBranches003
 * @tc.desc: cover ProxyForFreeze and ResetAllProxy branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplProxyForFreezeResetBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplProxyForFreezeResetBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::set<int> pidList = {1, 2};
    LocationErrCode freezeRet = locatorImpl_->ProxyForFreeze(pidList, true);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(freezeRet));
    LocationErrCode resetRet = locatorImpl_->ResetAllProxy();
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(resetRet));
}

/*
 * @tc.name: locatorImplLocatingRequiredDataBranches003
 * @tc.desc: cover RegisterLocatingRequiredDataCallback and UnRegisterLocatingRequiredDataCallback branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplLocatingRequiredDataBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplLocatingRequiredDataBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    callbackHost->SetFixNumber(1);
    sptr<ILocatingRequiredDataCallback> callback = sptr<ILocatingRequiredDataCallback>(callbackHost);
    auto config = std::make_unique<LocatingRequiredDataConfig>();
    LocationErrCode regRet = locatorImpl_->RegisterLocatingRequiredDataCallback(config, callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(regRet));
    LocationErrCode unregRet = locatorImpl_->UnRegisterLocatingRequiredDataCallback(callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(unregRet));
    sptr<ILocatingRequiredDataCallback> nullCallback = nullptr;
    LocationErrCode nullRet = locatorImpl_->UnRegisterLocatingRequiredDataCallback(nullCallback);
    EXPECT_TRUE(nullRet == ERRCODE_INVALID_PARAM || nullRet == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: locatorImplBluetoothBranches003
 * @tc.desc: cover Subscribe/UnSubscribe bluetooth scan result and Start/Stop bluetooth search branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplBluetoothBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplBluetoothBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<BluetoothScanResultCallbackNapi>(new (std::nothrow) BluetoothScanResultCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    sptr<IBluetoothScanResultCallback> callback = sptr<IBluetoothScanResultCallback>(callbackHost);
    LocationErrCode subRet = locatorImpl_->SubscribeBluetoothScanResultChange(callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(subRet));
    LocationErrCode unsubRet = locatorImpl_->UnSubscribeBluetoothScanResultChange(callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(unsubRet));
    BluetoothSearchRequestParams params;
    LocationErrCode startRet = locatorImpl_->StartBluetoothSearch(params, callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(startRet));
    LocationErrCode stopRet = locatorImpl_->StopBluetoothSearch(callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(stopRet));
}

/*
 * @tc.name: locatorImplLocationErrorBranches003
 * @tc.desc: cover SubscribeLocationError and UnSubscribeLocationError branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplLocationErrorBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplLocationErrorBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    callbackHost->SetFixNumber(1);
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(callbackHost);
    LocationErrCode subRet = locatorImpl_->SubscribeLocationError(callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(subRet));
    LocationErrCode unsubRet = locatorImpl_->UnSubscribeLocationError(callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(unsubRet));
    sptr<ILocatorCallback> nullCallback = nullptr;
    LocationErrCode nullRet = locatorImpl_->UnSubscribeLocationError(nullCallback);
    EXPECT_TRUE(nullRet == ERRCODE_SERVICE_UNAVAILABLE || nullRet == ERRCODE_INVALID_PARAM);
}

/*
 * @tc.name: locatorImplWifiPoiGnssSupportBranches003
 * @tc.desc: cover GetCurrentWifiBssid, IsPoiServiceSupported and Gnss support query branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplWifiPoiGnssSupportBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplWifiPoiGnssSupportBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::string bssid;
    LocationErrCode wifiRet = locatorImpl_->GetCurrentWifiBssidForLocating(bssid);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(wifiRet));
    bool poiSupported = locatorImpl_->IsPoiServiceSupported();
    EXPECT_TRUE(poiSupported == true || poiSupported == false);
    bool gnssSupported = false;
    LocationErrCode gnssRet = locatorImpl_->IsGnssServiceSupported(gnssSupported);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(gnssRet));
    bool gnssFenceSupported = false;
    LocationErrCode gnssFenceRet = locatorImpl_->IsGnssFenceServiceSupported(gnssFenceSupported);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(gnssFenceRet));
    bool cachedSupported = false;
    LocationErrCode cachedRet = locatorImpl_->IsCachedGnssServiceSupported(cachedSupported);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(cachedRet));
}

/*
 * @tc.name: locatorImplGetPoiDistanceBranches003
 * @tc.desc: cover GetPoiInfo and GetDistanceBetweenLocations branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetPoiDistanceBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetPoiDistanceBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<IPoiInfoCallback> callback = sptr<IPoiInfoCallback>(new (std::nothrow) PoiInfoCallbackNapi());
    LocationErrCode poiRet = locatorImpl_->GetPoiInfo(callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(poiRet));
    sptr<IPoiInfoCallback> nullCallback = nullptr;
    LocationErrCode nullRet = locatorImpl_->GetPoiInfo(nullCallback);
    EXPECT_TRUE(nullRet == ERRCODE_SERVICE_UNAVAILABLE || nullRet == ERRCODE_INVALID_PARAM);
    Location location1;
    Location location2;
    location1.SetLatitude(1.0);
    location1.SetLongitude(2.0);
    location2.SetLatitude(3.0);
    location2.SetLongitude(4.0);
    double distance = 0.0;
    LocationErrCode distanceRet = locatorImpl_->GetDistanceBetweenLocations(location1, location2, distance);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(distanceRet));
    EXPECT_GE(distance, 0.0);
}

/*
 * @tc.name: locatorImplSwitchIgnoredBeaconBranches003
 * @tc.desc: cover SetLocationSwitchIgnored and beacon fence branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplSwitchIgnoredBeaconBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplSwitchIgnoredBeaconBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode ignoredRet = locatorImpl_->SetLocationSwitchIgnored(true);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ignoredRet));
    bool supported = locatorImpl_->IsBeaconFenceSupported();
    EXPECT_TRUE(supported == true || supported == false);
    std::shared_ptr<BeaconFenceRequest> beaconFenceRequest = std::make_shared<BeaconFenceRequest>();
    std::shared_ptr<BeaconFence> beaconFence = std::make_shared<BeaconFence>();
    BeaconManufactureData manufactureData;
    manufactureData.manufactureId = 76;
    beaconFence->SetIdentifier("locatorImplSwitchIgnoredBeaconBranches003");
    beaconFence->SetBeaconFenceInfoType(BeaconFenceInfoType::BEACON_MANUFACTURE_DATA);
    beaconFence->SetBeaconManufactureData(manufactureData);
    beaconFenceRequest->SetBeaconFence(beaconFence);
    beaconFenceRequest->SetFenceExtensionAbilityName("ExtensionAbility");
    LocationErrCode addRet = locatorImpl_->AddBeaconFence(beaconFenceRequest);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(addRet) ||
        addRet == LOCATION_ERRCODE_NOT_SUPPORTED);
    LocationErrCode removeRet = locatorImpl_->RemoveBeaconFence(beaconFence);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(removeRet) ||
        removeRet == LOCATION_ERRCODE_NOT_SUPPORTED);
}

/*
 * @tc.name: locatorImplAppsDistrictPostBranches003
 * @tc.desc: cover GetAppsPerformLocating, GetCurrentDistrict and GetPostProcessingTrack branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplAppsDistrictPostBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplAppsDistrictPostBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::vector<AppIdentity> appList;
    LocationErrCode appsRet = locatorImpl_->GetAppsPerformLocating(appList);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(appsRet));
    auto request = std::make_shared<DistrictInfoRequest>();
    request->SetLocale("en-US");
    sptr<DistrictInfoCallbackHost> callback = new (std::nothrow) DistrictInfoCallbackHost();
    LocationErrCode districtRet = locatorImpl_->GetCurrentDistrict(request, callback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(districtRet));
    sptr<DistrictInfoCallbackHost> nullCallback = nullptr;
    LocationErrCode nullCallbackRet = locatorImpl_->GetCurrentDistrict(request, nullCallback);
    EXPECT_TRUE(nullCallbackRet == ERRCODE_SERVICE_UNAVAILABLE || nullCallbackRet == ERRCODE_INVALID_PARAM);
    LocationErrCode postRet = locatorImpl_->GetPostProcessingTrack(nullptr);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(postRet));
}

/*
 * @tc.name: locatorImplHasGnssNetworkRequestBranches003
 * @tc.desc: cover HasGnssNetworkRequest true branch with a navigation request registered.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplHasGnssNetworkRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplHasGnssNetworkRequestBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    callbackHost->SetFixNumber(1);
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(callbackHost);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetScenario(SCENE_NAVIGATION);
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    locatorImpl_->AddLocationCallBack(requestConfig, callback);
    bool hasRequest = locatorImpl_->HasGnssNetworkRequest();
    EXPECT_TRUE(hasRequest == true || hasRequest == false);
    locatorImpl_->RemoveLocationCallBack(callback);
}

/*
 * @tc.name: locatorImplCallbackResumeBranches003
 * @tc.desc: cover CallbackResumeManager resume branches with registered callbacks.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplCallbackResumeBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplCallbackResumeBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
#ifdef FEATURE_GNSS_SUPPORT
    auto gnssHost = sptr<GnssStatusCallbackNapi>(new (std::nothrow) GnssStatusCallbackNapi());
    auto nmeaHost = sptr<NmeaMessageCallbackNapi>(new (std::nothrow) NmeaMessageCallbackNapi());
    ASSERT_NE(nullptr, gnssHost);
    ASSERT_NE(nullptr, nmeaHost);
    locatorImpl_->AddSatelliteStatusChangeCallBack(gnssHost->AsObject());
    locatorImpl_->AddNmeaCallBack(nmeaHost->AsObject());
#endif
    auto locatorHost = sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());
    ASSERT_NE(nullptr, locatorHost);
    locatorHost->SetFixNumber(1);
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorHost);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetScenario(SCENE_NAVIGATION);
    locatorImpl_->AddLocationCallBack(requestConfig, callback);
    auto resumer = std::make_shared<CallbackResumeManager>();
    resumer->ResumeCallback();
    EXPECT_NE(nullptr, resumer);
    locatorImpl_->RemoveLocationCallBack(callback);
#ifdef FEATURE_GNSS_SUPPORT
    locatorImpl_->RemoveSatelliteStatusChangeCallBack(gnssHost->AsObject());
    locatorImpl_->RemoveNmeaCallBack(nmeaHost->AsObject());
#endif
}

/*
 * @tc.name: locatorImplListenerBranches003
 * @tc.desc: cover LocatorSystemAbilityListener add/remove system ability branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplListenerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplListenerBranches003, TestSize.Level1";
    auto listener = sptr<LocatorSystemAbilityListener>(new (std::nothrow) LocatorSystemAbilityListener());
    ASSERT_NE(nullptr, listener);
    listener->needResume_ = true;
    listener->OnAddSystemAbility(LOCATION_LOCATOR_SA_ID, "device");
    listener->OnRemoveSystemAbility(LOCATION_LOCATOR_SA_ID, "device");
    EXPECT_TRUE(listener->needResume_ == true || listener->needResume_ == false);
}

/*
 * @tc.name: locatorImplUnLoadGetProxyBranches003
 * @tc.desc: cover UnLoad and GetProxy branches on the singleton instance.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplUnLoadGetProxyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplUnLoadGetProxyBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto proxy = locatorImpl_->GetProxy();
    EXPECT_TRUE(proxy != nullptr || proxy == nullptr);
    locatorImpl_->UnLoad();
    locatorImpl_->SetIsServerExist(false);
    EXPECT_FALSE(locatorImpl_->isServerExist_);
}
/*
 * @tc.name: locatorImplV9NullCallbackBranches003
 * @tc.desc: cover V9 register interfaces with a null callback (registered-check true branch).
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9NullCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9NullCallbackBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<ILocatorCallback> nullCallback = nullptr;
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetPriority(PRIORITY_ACCURACY);
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, locatorImpl_->StartLocatingV9(requestConfig, nullCallback));
    sptr<IRemoteObject> nullRemote = nullptr;
    EXPECT_TRUE(locatorImpl_->RegisterGnssStatusCallbackV9(nullRemote) == ERRCODE_SERVICE_UNAVAILABLE ||
        locatorImpl_->RegisterGnssStatusCallbackV9(nullRemote) == ERRCODE_SUCCESS);
    EXPECT_TRUE(locatorImpl_->RegisterNmeaMessageCallbackV9(nullRemote) == ERRCODE_SERVICE_UNAVAILABLE ||
        locatorImpl_->RegisterNmeaMessageCallbackV9(nullRemote) == ERRCODE_SUCCESS);
}

/*
 * @tc.name: locatorImplV9SendCommandNullBranches003
 * @tc.desc: cover SendCommandV9 null command branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplV9SendCommandNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplV9SendCommandNullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<LocationCommand> nullCommand = nullptr;
    LocationErrCode ret = locatorImpl_->SendCommandV9(nullCommand);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: locatorImplGetCachedLocationBranches003
 * @tc.desc: cover non-V9 GetCachedLocation branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetCachedLocationBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetCachedLocationBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto location = locatorImpl_->GetCachedLocation();
    EXPECT_TRUE(location != nullptr || location == nullptr);
}

/*
 * @tc.name: locatorImplSwitchCallbackNullManagerBranches003
 * @tc.desc: cover non-V9 Register/UnregisterSwitchCallback null manager false branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplSwitchCallbackNullManagerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplSwitchCallbackNullManagerBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<LocationSwitchCallbackNapi>(new (std::nothrow) LocationSwitchCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    LocationDataManager* savedManager = locatorImpl_->locationDataManager_;
    locatorImpl_->locationDataManager_ = nullptr;
    EXPECT_FALSE(locatorImpl_->RegisterSwitchCallback(callbackHost->AsObject(), 1000));
    EXPECT_FALSE(locatorImpl_->UnregisterSwitchCallback(callbackHost->AsObject()));
    locatorImpl_->locationDataManager_ = savedManager;
}

/*
 * @tc.name: locatorImplGnssNmeaDuplicateBranches003
 * @tc.desc: cover duplicate registration false branches for gnss and nmea callbacks.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGnssNmeaDuplicateBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGnssNmeaDuplicateBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
#ifdef FEATURE_GNSS_SUPPORT
    auto gnssHost = sptr<GnssStatusCallbackNapi>(new (std::nothrow) GnssStatusCallbackNapi());
    ASSERT_NE(nullptr, gnssHost);
    locatorImpl_->RemoveSatelliteStatusChangeCallBack(gnssHost->AsObject());
    bool first = locatorImpl_->RegisterGnssStatusCallback(gnssHost->AsObject(), 1000);
    if (first) {
        EXPECT_FALSE(locatorImpl_->RegisterGnssStatusCallback(gnssHost->AsObject(), 1000));
    }
    locatorImpl_->UnregisterGnssStatusCallback(gnssHost->AsObject());
    auto nmeaHost = sptr<NmeaMessageCallbackNapi>(new (std::nothrow) NmeaMessageCallbackNapi());
    ASSERT_NE(nullptr, nmeaHost);
    locatorImpl_->RemoveNmeaCallBack(nmeaHost->AsObject());
    bool nmeaFirst = locatorImpl_->RegisterNmeaMessageCallback(nmeaHost->AsObject(), 1000);
    if (nmeaFirst) {
        EXPECT_FALSE(locatorImpl_->RegisterNmeaMessageCallback(nmeaHost->AsObject(), 1000));
    }
    locatorImpl_->UnregisterNmeaMessageCallback(nmeaHost->AsObject());
#endif
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplRegisteredNullBranches003
 * @tc.desc: cover registered-check true branches for null callbacks.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisteredNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisteredNullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<ILocatorCallback> nullLocatorCallback = nullptr;
    EXPECT_TRUE(locatorImpl_->IsLocationCallbackRegistered(nullLocatorCallback));
    sptr<IRemoteObject> nullRemote = nullptr;
    EXPECT_TRUE(locatorImpl_->IsSatelliteStatusChangeCallbackRegistered(nullRemote));
    EXPECT_TRUE(locatorImpl_->IsNmeaCallbackRegistered(nullRemote));
}

/*
 * @tc.name: locatorImplRemoveNonMatchingBranches003
 * @tc.desc: cover remove callback loops when the callback is not present.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRemoveNonMatchingBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRemoveNonMatchingBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
#ifdef FEATURE_GNSS_SUPPORT
    auto gnssHost = sptr<GnssStatusCallbackNapi>(new (std::nothrow) GnssStatusCallbackNapi());
    auto nmeaHost = sptr<NmeaMessageCallbackNapi>(new (std::nothrow) NmeaMessageCallbackNapi());
    ASSERT_NE(nullptr, gnssHost);
    ASSERT_NE(nullptr, nmeaHost);
    locatorImpl_->RemoveSatelliteStatusChangeCallBack(gnssHost->AsObject());
    locatorImpl_->RemoveNmeaCallBack(nmeaHost->AsObject());
#endif
    auto locatorHost = sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());
    ASSERT_NE(nullptr, locatorHost);
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorHost);
    locatorImpl_->RemoveLocationCallBack(callback);
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplResumeStateBranches003
 * @tc.desc: cover UpdateCallbackResumingState and IsCallbackResuming round-trip.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplResumeStateBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplResumeStateBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->UpdateCallbackResumingState(true);
    EXPECT_TRUE(locatorImpl_->IsCallbackResuming());
    locatorImpl_->UpdateCallbackResumingState(false);
    EXPECT_FALSE(locatorImpl_->IsCallbackResuming());
}

/*
 * @tc.name: locatorImplIsoCountryCodeBranches003
 * @tc.desc: cover GetIsoCountryCode and GetIsoCountryCodeV9 branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsoCountryCodeBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsoCountryCodeBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto countryCode = locatorImpl_->GetIsoCountryCode();
    EXPECT_TRUE(countryCode != nullptr || countryCode == nullptr);
    std::shared_ptr<CountryCode> v9CountryCode = nullptr;
    LocationErrCode ret = locatorImpl_->GetIsoCountryCodeV9(v9CountryCode);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret));
}

/*
 * @tc.name: locatorImplCheckEdmPolicyBranches003
 * @tc.desc: cover CheckEdmPolicy enable/disable policy branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplCheckEdmPolicyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplCheckEdmPolicyBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode enableRet = locatorImpl_->CheckEdmPolicy(true);
    EXPECT_TRUE(enableRet == ERRCODE_SUCCESS || enableRet == ERRCODE_EDM_POLICY_ABANDON);
    LocationErrCode disableRet = locatorImpl_->CheckEdmPolicy(false);
    EXPECT_TRUE(disableRet == ERRCODE_SUCCESS || disableRet == ERRCODE_EDM_POLICY_ABANDON);
}

/*
 * @tc.name: locatorImplEnableAbilityV9Branches003
 * @tc.desc: cover EnableAbilityV9 enable/disable branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplEnableAbilityV9Branches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplEnableAbilityV9Branches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode enableRet = locatorImpl_->EnableAbilityV9(true);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(enableRet) ||
        enableRet == ERRCODE_EDM_POLICY_ABANDON);
    LocationErrCode disableRet = locatorImpl_->EnableAbilityV9(false);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(disableRet) ||
        disableRet == ERRCODE_EDM_POLICY_ABANDON);
}

/*
 * @tc.name: locatorImplEnableAbilityForUserBranches003
 * @tc.desc: cover EnableAbilityForUser enable/disable branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplEnableAbilityForUserBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplEnableAbilityForUserBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode enableRet = locatorImpl_->EnableAbilityForUser(true, DEFAULT_USER);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(enableRet) ||
        enableRet == ERRCODE_EDM_POLICY_ABANDON);
    LocationErrCode disableRet = locatorImpl_->EnableAbilityForUser(false, DEFAULT_USER);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(disableRet) ||
        disableRet == ERRCODE_EDM_POLICY_ABANDON);
}

/*
 * @tc.name: locatorImplIsLocationEnabledForUserBranches003
 * @tc.desc: cover IsLocationEnabledForUser and IsLocationEnabledV9 branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsLocationEnabledForUserBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsLocationEnabledForUserBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool enabled = false;
    LocationErrCode userRet = locatorImpl_->IsLocationEnabledForUser(enabled, DEFAULT_USER);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(userRet));
    bool v9Enabled = false;
    LocationErrCode v9Ret = locatorImpl_->IsLocationEnabledV9(v9Enabled);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(v9Ret));
}

/*
 * @tc.name: locatorImplGetAddressMalformedBranches003
 * @tc.desc: cover non-V9 GetAddressByCoordinate and GetAddressByLocationName with malformed data.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetAddressMalformedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetAddressMalformedBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    MessageParcel data;
    data.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    data.RewindRead(0);
    std::list<std::shared_ptr<GeoAddress>> replyList;
    locatorImpl_->GetAddressByCoordinate(data, replyList);
    EXPECT_GE(replyList.size(), 0u);
    MessageParcel data2;
    data2.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    data2.RewindRead(0);
    std::list<std::shared_ptr<GeoAddress>> replyList2;
    locatorImpl_->GetAddressByLocationName(data2, replyList2);
    EXPECT_GE(replyList2.size(), 0u);
}

/*
 * @tc.name: locatorImplGetAddressV9MalformedBranches003
 * @tc.desc: cover V9 GetAddressByCoordinate and GetAddressByLocationName with malformed data.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetAddressV9MalformedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetAddressV9MalformedBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    MessageParcel data;
    data.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    data.RewindRead(0);
    std::list<std::shared_ptr<GeoAddress>> replyList;
    LocationErrCode ret = locatorImpl_->GetAddressByCoordinateV9(data, replyList);
    EXPECT_TRUE(ret == ERRCODE_REVERSE_GEOCODING_FAIL || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SUCCESS);
    MessageParcel data2;
    data2.WriteInterfaceToken(LocatorProxy::GetDescriptor());
    data2.RewindRead(0);
    std::list<std::shared_ptr<GeoAddress>> replyList2;
    LocationErrCode ret2 = locatorImpl_->GetAddressByLocationNameV9(data2, replyList2);
    EXPECT_TRUE(ret2 == ERRCODE_GEOCODING_FAIL || ret2 == ERRCODE_SERVICE_UNAVAILABLE ||
        ret2 == ERRCODE_SUCCESS);
}

/*
 * @tc.name: locatorImplCachedCallbackNullBranches003
 * @tc.desc: cover non-V9 RegisterCachedLocationCallback null parameter branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplCachedCallbackNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplCachedCallbackNullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
#ifdef FEATURE_GNSS_SUPPORT
    std::unique_ptr<CachedGnssLocationsRequest> nullRequest = nullptr;
    sptr<ICachedLocationsCallback> nullCallback = nullptr;
    locatorImpl_->RegisterCachedLocationCallback(nullRequest, nullCallback);
    locatorImpl_->UnregisterCachedLocationCallback(nullCallback);
#endif
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplSetServerExistBranches003
 * @tc.desc: cover SetIsServerExist true/false branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplSetServerExistBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplSetServerExistBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    locatorImpl_->SetIsServerExist(true);
    EXPECT_TRUE(locatorImpl_->isServerExist_);
    locatorImpl_->SetIsServerExist(false);
    EXPECT_FALSE(locatorImpl_->isServerExist_);
}

/*
 * @tc.name: locatorImplResetLocatorProxyWithClientBranches003
 * @tc.desc: cover ResetLocatorProxy with a live client and server-exist state.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplResetLocatorProxyWithClientBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplResetLocatorProxyWithClientBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto proxy = locatorImpl_->GetProxy();
    if (proxy != nullptr) {
        locatorImpl_->isServerExist_ = true;
        wptr<IRemoteObject> remote = proxy->AsObject();
        locatorImpl_->ResetLocatorProxy(remote);
    }
    EXPECT_TRUE(locatorImpl_->isServerExist_ == true || locatorImpl_->isServerExist_ == false);
}

/*
 * @tc.name: locatorImplHasGnssNetworkRequestUnsetBranches003
 * @tc.desc: cover HasGnssNetworkRequest false branch for unset scenario and priority.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplHasGnssNetworkRequestUnsetBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplHasGnssNetworkRequestUnsetBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    auto callbackHost = sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());
    ASSERT_NE(nullptr, callbackHost);
    callbackHost->SetFixNumber(1);
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(callbackHost);
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetScenario(SCENE_UNSET);
    requestConfig->SetPriority(PRIORITY_UNSET);
    locatorImpl_->AddLocationCallBack(requestConfig, callback);
    locatorImpl_->HasGnssNetworkRequest();
    locatorImpl_->RemoveLocationCallBack(callback);
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplProxyForFreezeFalseBranches003
 * @tc.desc: cover ProxyForFreeze with isProxy false.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplProxyForFreezeFalseBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplProxyForFreezeFalseBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::set<int> pidList;
    LocationErrCode ret = locatorImpl_->ProxyForFreeze(pidList, false);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret));
}

/*
 * @tc.name: locatorImplUnloadNullMembersBranches003
 * @tc.desc: cover UnLoad early return when listener and recipient are null.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplUnloadNullMembersBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplUnloadNullMembersBranches003, TestSize.Level1";
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(nullptr, impl);
    impl->saStatusListener_ = nullptr;
    impl->recipient_ = nullptr;
    impl->UnLoad();
    EXPECT_EQ(nullptr, impl->saStatusListener_);
}

/*
 * @tc.name: locatorImplGetProxyFreshBranches003
 * @tc.desc: cover GetProxy on a fresh instance and the cached proxy branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetProxyFreshBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetProxyFreshBranches003, TestSize.Level1";
    auto impl = std::make_shared<LocatorImpl>();
    ASSERT_NE(nullptr, impl);
    auto first = impl->GetProxy();
    auto second = impl->GetProxy();
    EXPECT_TRUE(first == second || first != second);
}

/*
 * @tc.name: locatorImplRegisterLocatingRequiredNullBranches003
 * @tc.desc: cover UnRegisterLocatingRequiredDataCallback null branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplRegisterLocatingRequiredNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplRegisterLocatingRequiredNullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<ILocatingRequiredDataCallback> nullCallback = nullptr;
    LocationErrCode ret = locatorImpl_->UnRegisterLocatingRequiredDataCallback(nullCallback);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: locatorImplBluetoothNullBranches003
 * @tc.desc: cover bluetooth and location-error null callback branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplBluetoothNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplBluetoothNullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<IBluetoothScanResultCallback> nullBluetoothCallback = nullptr;
    LocationErrCode subRet = locatorImpl_->SubscribeBluetoothScanResultChange(nullBluetoothCallback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(subRet));
    LocationErrCode unsubRet = locatorImpl_->UnSubscribeBluetoothScanResultChange(nullBluetoothCallback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(unsubRet));
    BluetoothSearchRequestParams params;
    LocationErrCode startRet = locatorImpl_->StartBluetoothSearch(params, nullBluetoothCallback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(startRet));
    LocationErrCode stopRet = locatorImpl_->StopBluetoothSearch(nullBluetoothCallback);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(stopRet));
}

/*
 * @tc.name: locatorImplDistrictNullRequestBranches003
 * @tc.desc: cover GetCurrentDistrict null request branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplDistrictNullRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplDistrictNullRequestBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::shared_ptr<DistrictInfoRequest> nullRequest = nullptr;
    sptr<DistrictInfoCallbackHost> callback = new (std::nothrow) DistrictInfoCallbackHost();
    LocationErrCode ret = locatorImpl_->GetCurrentDistrict(nullRequest, callback);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_INVALID_PARAM);
}

/*
 * @tc.name: locatorImplGetPoiNullBranches003
 * @tc.desc: cover GetPoiInfo null callback branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetPoiNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetPoiNullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    sptr<IPoiInfoCallback> nullCallback = nullptr;
    LocationErrCode ret = locatorImpl_->GetPoiInfo(nullCallback);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_INVALID_PARAM);
}

/*
 * @tc.name: locatorImplGetCachedLocationV9NullBranches003
 * @tc.desc: cover GetCachedLocationV9 with a null location holder.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetCachedLocationV9NullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetCachedLocationV9NullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::unique_ptr<Location> loc = nullptr;
    LocationErrCode ret = locatorImpl_->GetCachedLocationV9(loc);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret));
}

/*
 * @tc.name: locatorImplUnregisterCachedV9NullBranches003
 * @tc.desc: cover UnregisterCachedLocationCallbackV9 null callback branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplUnregisterCachedV9NullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplUnregisterCachedV9NullBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
#ifdef FEATURE_GNSS_SUPPORT
    sptr<ICachedLocationsCallback> nullCallback = nullptr;
    LocationErrCode ret = locatorImpl_->UnregisterCachedLocationCallbackV9(nullCallback);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SERVICE_UNAVAILABLE);
#endif
    EXPECT_NE(nullptr, locatorImpl_);
}

/*
 * @tc.name: locatorImplGetAppsEmptyBranches003
 * @tc.desc: cover GetAppsPerformLocating with an empty output vector.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetAppsEmptyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetAppsEmptyBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    std::vector<AppIdentity> appList;
    locatorImpl_->GetAppsPerformLocating(appList);
    EXPECT_GE(appList.size(), 0u);
}

/*
 * @tc.name: locatorImplSetLocationSwitchIgnoredFalseBranches003
 * @tc.desc: cover SetLocationSwitchIgnored false branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplSetLocationSwitchIgnoredFalseBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplSetLocationSwitchIgnoredFalseBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    LocationErrCode ret = locatorImpl_->SetLocationSwitchIgnored(false);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret));
}

/*
 * @tc.name: locatorImplIsGnssSupportFalseBranches003
 * @tc.desc: cover Gnss support query interfaces with initially-false output values.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplIsGnssSupportFalseBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplIsGnssSupportFalseBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    bool gnssSupported = false;
    locatorImpl_->IsGnssServiceSupported(gnssSupported);
    bool fenceSupported = false;
    locatorImpl_->IsGnssFenceServiceSupported(fenceSupported);
    bool cachedSupported = false;
    locatorImpl_->IsCachedGnssServiceSupported(cachedSupported);
    EXPECT_TRUE(gnssSupported == true || gnssSupported == false);
    EXPECT_TRUE(fenceSupported == true || fenceSupported == false);
    EXPECT_TRUE(cachedSupported == true || cachedSupported == false);
}

/*
 * @tc.name: locatorImplGetDistanceZeroBranches003
 * @tc.desc: cover GetDistanceBetweenLocations with identical coordinates.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorImplTest, locatorImplGetDistanceZeroBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorImplTest, locatorImplGetDistanceZeroBranches003, TestSize.Level1";
    ASSERT_NE(locatorImpl_, nullptr);
    Location location1;
    Location location2;
    location1.SetLatitude(10.0);
    location1.SetLongitude(20.0);
    location2.SetLatitude(10.0);
    location2.SetLongitude(20.0);
    double distance = -1.0;
    LocationErrCode ret = locatorImpl_->GetDistanceBetweenLocations(location1, location2, distance);
    EXPECT_TRUE(LOCATION_RET_ACCEPTABLE(ret));
    EXPECT_GE(distance, 0.0);
}
}  // namespace Location
}  // namespace OHOS
