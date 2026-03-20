/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_SCENE_DATA_MINING_CONTROL_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_SCENE_DATA_MINING_CONTROL_H

#include <cstdint>
#include <string>

namespace OHOS::DataMining {
#if defined(__GNUC__)
#define DATA_MINING_API __attribute__((visibility("default")))
#else
#define DATA_MINING_API
#endif

enum class SceneDataMiningRequestCode : uint32_t {
    ENABLE_SCENE = 1,
    DISABLE_SCENE,
};

DATA_MINING_API int32_t EnableSceneDataMining(const std::string &scene);
DATA_MINING_API int32_t DisableSceneDataMining(const std::string &scene);
} // namespace OHOS::DataMining

#undef DATA_MINING_API

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_SCENE_DATA_MINING_CONTROL_H
