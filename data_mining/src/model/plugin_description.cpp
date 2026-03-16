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

#include "model/plugin_description.h"

namespace OHOS::DataMining {
bool Element::Marshal(json &node) const
{
    SetValue(node[GET_NAME(key)], key);
    SetValue(node[GET_NAME(value)], value);
    return true;
}

bool Element::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(key), key);
    GetValue(node, GET_NAME(value), value);
    return true;
}

bool TypeDescription::Marshal(json &node) const
{
    SetValue(node[GET_NAME(typeName)], typeName);
    SetValue(node[GET_NAME(elements)], elements);
    return true;
}

bool TypeDescription::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(typeName), typeName);
    GetValue(node, GET_NAME(elements), elements);
    return true;
}

bool OPDescription::Marshal(json &node) const
{
    SetValue(node[GET_NAME(name)], name);
    SetValue(node[GET_NAME(type)], type);
    SetValue(node[GET_NAME(input)], input);
    SetValue(node[GET_NAME(output)], output);
    return true;
}

bool OPDescription::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(name), name);
    GetValue(node, GET_NAME(type), type);
    GetValue(node, GET_NAME(input), input);
    GetValue(node, GET_NAME(output), output);
    return true;
}

bool LibInfo::Marshal(json &node) const
{
    SetValue(node[GET_NAME(path)], path);
    return true;
}

bool LibInfo::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(path), path);
    return true;
}

bool SAInfo::Marshal(json &node) const
{
    SetValue(node[GET_NAME(said)], said);
    SetValue(node[GET_NAME(code)], code);
    return true;
}

bool SAInfo::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(said), said);
    GetValue(node, GET_NAME(code), code);
    return true;
}

bool ExtensionInfo::Marshal(json &node) const
{
    SetValue(node[GET_NAME(uri)], uri);
    return true;
}

bool ExtensionInfo::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(uri), uri);
    return true;
}

bool PluginDescription::Marshal(json &node) const
{
    SetValue(node[GET_NAME(ops)], ops);
    SetValue(node[GET_NAME(libs)], libs);
    SetValue(node[GET_NAME(extension)], extension);
    SetValue(node[GET_NAME(sa)], sa);
    return true;
}

bool PluginDescription::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(ops), ops);
    GetValue(node, GET_NAME(libs), libs);
    GetValue(node, GET_NAME(extension), extension);
    GetValue(node, GET_NAME(sa), sa);
    return true;
}
} // namespace OHOS::DataMining
