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

#include "app_identity.h"
#include "parameter.h"

namespace OHOS {
namespace Location {
static constexpr size_t MASK_KEEP_TAIL_COUNT = 4;
static constexpr const char* BETA_USER_TYPE = "const.logsystem.versiontype";
static constexpr int64_t BETA_USER_TYPE_LEN = 16;
static constexpr const char* BETA_USER = "beta";

static std::string MaskTokenId(const std::string& raw)
{
    if (raw.size() <= MASK_KEEP_TAIL_COUNT) {
        return raw;
    }
    return std::string(raw.size() - MASK_KEEP_TAIL_COUNT, '*') + raw.substr(raw.size() - MASK_KEEP_TAIL_COUNT);
}

static bool IsBetaUser()
{
    static const bool isBeta = []() {
        char value[BETA_USER_TYPE_LEN] = { 0 };
        int32_t ret = GetParameter(BETA_USER_TYPE, "", value, BETA_USER_TYPE_LEN - 1);
        if (ret < 0 || strlen(value) == 0) {
            return false;
        }
        return std::string(value) == BETA_USER;
    }();
    return isBeta;
}

AppIdentity::AppIdentity()
{
    uid_ = 0;
    pid_ = 0;
    tokenId_ = 0;
    tokenIdEx_ = 0;
    firstTokenId_ = 0;
    bundleName_ = "";
}

AppIdentity::AppIdentity(pid_t uid, pid_t pid, uint32_t tokenId, uint64_t tokenIdEx, uint32_t firstTokenId)
    : uid_(uid), pid_(pid), tokenId_(tokenId), tokenIdEx_(tokenIdEx), firstTokenId_(firstTokenId)
{
}

std::string AppIdentity::ToString() const
{
    if (IsBetaUser()) {
        std::string str = "uid : " + std::to_string(uid_) +
            ", pid : " + std::to_string(pid_) +
            ", Id : " + std::to_string(tokenId_) +
            ", IdEx : " + std::to_string(tokenIdEx_) +
            ", firstId : " + std::to_string(firstTokenId_) +
            ", bundleName : " + bundleName_;
        return str;
    }
    std::string str = "uid : " + std::to_string(uid_) +
        ", pid : " + std::to_string(pid_) +
        ", Id : " + MaskTokenId(std::to_string(tokenId_)) +
        ", IdEx : " + MaskTokenId(std::to_string(tokenIdEx_)) +
        ", firstId : " + MaskTokenId(std::to_string(firstTokenId_)) +
        ", bundleName : " + bundleName_;
    return str;
}
} // namespace Location
} // namespace OHOS