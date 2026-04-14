# Data Mining 新机制一图看懂

这份文档专门给内部同学快速上手使用。目标只有一个：看完以后，马上知道 `plugin.json`、`Schema`、`Record`、`RecordBatch`、`pipeline.json` 分别负责什么，以及一条数据在 Source、Operator、Sink 之间是怎么流转的。

## 一分钟先记住

- `plugin.json` 负责声明“这个算子吃什么、吐什么”。
- `Schema` 负责定义一行数据有哪些字段、每个字段是什么类型。
- `Record` 表示一行数据。
- `RecordBatch` 表示一批数据，也是节点之间真正传递的统一载体。
- `pipeline.json` 负责把多个节点串起来，形成完整数据链路。
- `ops.name`、`pipeline.name`、`node.name`、`opName` 这类名字标识默认大小写不敏感；只有 `input/output` 里的字段名大小写敏感。

## 总体机制图

```mermaid
flowchart LR
    A["plugin.json<br/>声明输入输出契约"] --> B["框架加载插件描述"]
    B --> C["Source<br/>按 Schema 产出 RecordBatch"]
    C --> D["Runtime<br/>按 pipeline.json 转发"]
    D --> E["Operator<br/>按字段名读取输入<br/>生成新的 RecordBatch"]
    E --> F["Sink<br/>保存、打印或上报结果"]
    C -. "字段缺失时<br/>通过 Schema 对齐和 NULL 语义兼容" .-> E
```

## 四个对象分别是什么

| 对象 | 作用 | 你该怎么理解 |
| --- | --- | --- |
| `Schema` | 定义字段结构 | 相当于一张“表头” |
| `Record` | 表示一行数据 | 相当于一条具体记录 |
| `RecordBatch` | 表示一批数据 | 节点之间统一传这个 |
| `plugin.json` | 描述输入输出契约 | 算子的“数据接口说明书” |

## 小场景：设备电量归一化

这个仓库已经准备好一条最适合教学的小链路：

- `demo_timer_source` 定时产出设备电量
- `demo_normalize_operator` 把 `battery` 转成 `battery_ratio`
- `demo_log_sink` 打印最终结果

对应的 pipeline 文件是：

- `udmf/data_mining_demo/config/pipelines/device_battery_demo_pipeline.json`

### 数据流转图

```mermaid
flowchart LR
    A["demo_timer_source<br/>输出 DeviceInfo"] --> B["demo_normalize_operator<br/>输入 DeviceInfo<br/>输出 NormResult"]
    B --> C["demo_log_sink<br/>打印 NormResult"]
```

### 时序图

```mermaid
sequenceDiagram
    participant Source as demo_timer_source
    participant Runtime as PipelineRuntime
    participant Operator as demo_normalize_operator
    participant Sink as demo_log_sink

    Source->>Runtime: Notify(context, "demo.timer.tick", DeviceInfo RecordBatch)
    Runtime->>Operator: Dispatch(DeviceInfo RecordBatch)
    Operator->>Runtime: Notify(context, "demo.normalized", NormResult RecordBatch)
    Runtime->>Sink: Save(NormResult RecordBatch)
```

### 输入长什么样

`demo_timer_source` 产出一条 `DeviceInfo`：

| 字段 | 类型 | 示例值 |
| --- | --- | --- |
| `device_id` | `STRING` | `phone_001` |
| `battery` | `INT32` | `85` |
| `timestamp` | `INT64` | `1234567890` |

### 输出长什么样

`demo_normalize_operator` 产出一条 `NormResult`：

| 字段 | 类型 | 示例值 |
| --- | --- | --- |
| `device_id` | `STRING` | `phone_001` |
| `battery_ratio` | `DOUBLE` | `0.85` |
| `timestamp` | `INT64` | `1234567890` |

## 对应配置怎么写

### Source 的输出声明

文件：

- `udmf/data_mining_demo/config/plugins/demo_timer_source_plugin.json`

核心意思是：这个 Source 会产出一个 `DeviceInfo`。

```json
"output": {
  "typeName": "DeviceInfo",
  "elements": [
    { "key": "device_id", "type": "STRING" },
    { "key": "battery", "type": "INT32" },
    { "key": "timestamp", "type": "INT64" }
  ]
}
```

### Operator 的输入输出声明

文件：

- `udmf/data_mining_demo/config/plugins/demo_normalize_operator_plugin.json`

重点看两件事：

- `input.elements[].required` 只对输入有意义，用来表达这个算子依赖哪些字段。
- `output.elements` 只描述产出 schema，不需要 `required`。

```json
{
  "name": "demo_normalize_operator",
  "type": "operator",
  "input": {
    "typeName": "DeviceInfo",
    "elements": [
      { "key": "device_id", "type": "STRING", "required": true },
      { "key": "battery", "type": "INT32", "required": true },
      { "key": "timestamp", "type": "INT64", "required": false }
    ]
  },
  "output": {
    "typeName": "NormResult",
    "elements": [
      { "key": "device_id", "type": "STRING" },
      { "key": "battery_ratio", "type": "DOUBLE" },
      { "key": "timestamp", "type": "INT64" }
    ]
  }
}
```

## 为什么这个机制更适合多人协作

以前大家更容易把数据当成“某个 C++ 对象”来传，协作时最容易出现两个问题：

- 下游根本不知道上游到底会给哪些字段。
- 新增字段、老字段废弃、不同版本算子共存时，兼容规则容易散落在各个类里。

现在统一成 `Schema + Record + RecordBatch + plugin.json` 以后，好处就很直接：

- 输入输出契约放在 `plugin.json`，一眼就能看懂。
- 运行时传递的是统一数据模型，不依赖某个业务类。
- 算子按字段名读取，天然更适合做兼容演进。
- `RecordBatch` 天然适合批量处理、合流和投影。

## 兼容演进怎么理解

最推荐的演进方式是：只新增字段，不原地改旧字段。

下面这个例子最容易理解：

```mermaid
flowchart TD
    A["旧版 Source<br/>DeviceInfo(device_id, battery)"] --> C["demo_normalize_operator"]
    B["新版 Source<br/>DeviceInfo(device_id, battery, timestamp)"] --> C
    C --> D["NormResult(device_id, battery_ratio, timestamp)"]
```

这里的关键点是：

- `device_id`、`battery` 是算子真正依赖的输入字段。
- `timestamp` 可以先按可选字段处理。
- 老 Source 还没升级时，算子也不应该因为没有 `timestamp` 就失败。

更完整的演进规则见：

- `udmf/data_mining/SCHEMA_EVOLUTION_GUIDE.md`

## 看代码时先看哪几个文件

如果你第一次接触这套机制，建议按下面顺序看：

1. `udmf/data_mining_demo/config/pipelines/device_battery_demo_pipeline.json`
2. `udmf/data_mining_demo/config/plugins/demo_timer_source_plugin.json`
3. `udmf/data_mining_demo/config/plugins/demo_normalize_operator_plugin.json`
4. `udmf/data_mining_demo/sources/demo_timer_source.cpp`
5. `udmf/data_mining_demo/operators/demo_normalize_operator.cpp`
6. `udmf/data_mining_demo/sinks/demo_log_sink.cpp`

## 给开发同学的记忆口诀

- 先在 `plugin.json` 里把输入输出讲清楚。
- Source 负责“产出什么字段”。
- Operator 负责“依赖哪些字段、变换成什么字段”。
- Sink 负责“最终怎么消费这批记录”。
- 节点之间永远传 `RecordBatch`，不要再想着传某个业务对象。
