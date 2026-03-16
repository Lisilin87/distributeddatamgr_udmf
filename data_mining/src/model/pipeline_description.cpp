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

#include "model/pipeline_description.h"

namespace OHOS::DataMining {
bool SourceSubscription::Marshal(json &node) const
{
    SetValue(node[GET_NAME(sourceName)], sourceName);
    SetValue(node[GET_NAME(topic)], topic);
    SetValue(node[GET_NAME(parameters)], parameters);
    return true;
}

bool SourceSubscription::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(sourceName), sourceName);
    GetValue(node, GET_NAME(topic), topic);
    GetValue(node, GET_NAME(parameters), parameters);
    return true;
}

bool SourceTimer::Marshal(json &node) const
{
    SetValue(node[GET_NAME(sourceName)], sourceName);
    SetValue(node[GET_NAME(interval)], interval);
    SetValue(node[GET_NAME(parameters)], parameters);
    return true;
}

bool SourceTimer::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(sourceName), sourceName);
    GetValue(node, GET_NAME(interval), interval);
    GetValue(node, GET_NAME(parameters), parameters);
    return true;
}

bool TriggerInfo::Marshal(json &node) const
{
    SetValue(node[GET_NAME(type)], type);
    SetValue(node[GET_NAME(interval)], interval);
    SetValue(node[GET_NAME(eventType)], eventType);
    SetValue(node[GET_NAME(nextOrAnd)], nextOrAnd);
    SetValue(node[GET_NAME(subscriptions)], subscriptions);
    SetValue(node[GET_NAME(timers)], timers);
    return true;
}

bool TriggerInfo::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(type), type);
    GetValue(node, GET_NAME(interval), interval);
    GetValue(node, GET_NAME(eventType), eventType);
    GetValue(node, GET_NAME(nextOrAnd), nextOrAnd);
    GetValue(node, GET_NAME(subscriptions), subscriptions);
    GetValue(node, GET_NAME(timers), timers);
    return true;
}

bool OpNode::Marshal(json &node) const
{
    SetValue(node[GET_NAME(opName)], opName);
    SetValue(node[GET_NAME(mode)], mode);
    SetValue(node[GET_NAME(topic)], topic);
    SetValue(node[GET_NAME(children)], children);
    SetValue(node[GET_NAME(output)], output);
    return true;
}

bool OpNode::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(opName), opName);
    GetValue(node, GET_NAME(mode), mode);
    GetValue(node, GET_NAME(topic), topic);
    GetValue(node, GET_NAME(children), children);
    GetValue(node, GET_NAME(output), output);
    return true;
}

bool PipelineDescription::Marshal(json &node) const
{
    SetValue(node[GET_NAME(name)], name);
    SetValue(node[GET_NAME(scene)], scene);
    SetValue(node[GET_NAME(trigger)], trigger);
    SetValue(node[GET_NAME(tree)], tree);
    return true;
}

bool PipelineDescription::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(name), name);
    GetValue(node, GET_NAME(scene), scene);
    GetValue(node, GET_NAME(trigger), trigger);
    GetValue(node, GET_NAME(tree), tree);
    return true;
}
} // namespace OHOS::DataMining
