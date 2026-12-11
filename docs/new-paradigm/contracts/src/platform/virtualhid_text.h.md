# Linux 虚拟键盘 UTF-8 文本节奏辅助（`virtualhid_text.h`）代码契约

> 文档状态：生效
> 目标代码文件：`src/platform/virtualhid_text.h`
> 所属产品能力：Linux 虚拟输入的非 ASCII 文本注入
> 上位依据：《代码契约规则》与 [ITR-20261212-001](../../../../iterations/ITR-20261212-001-修复%20Linux%20Unicode%20文本注入乱码.md) 产品变化
> 适用范围：把 UTF-8 文本拆成码点并按节奏逐码点交给注入回调
> 下位产物：对应实现、单元测试与契约一致性检查结果
> 变更依据：[`BIN-20261212-001-Linux Unicode 文本注入乱码.md`](../../../../inputs/BIN-20261212-001-Linux%20Unicode%20文本注入乱码.md) · 输入 001–005

## 文件定位

- 文件角色：Linux 平台输入辅助头文件，提供纯文本处理与节流调用，不直接接触虚拟设备。
- 所属组件：Sunshine Linux 平台输入（libvirtualhid 后端）。
- 核心对象：UTF-8 文本、码点视图、逐码点回调、码点间隔。
- 协作对象：`virtualhid_input.cpp`（文本注入调用方）、`tests/unit/platform/test_virtualhid_text.cpp`（验证）。

## 作用

把一段 UTF-8 文本安全地拆成按顺序排列的码点视图，并提供一个按码点逐个调用注入回调、在相邻码点之间等待指定时长的辅助函数，使调用方能够给目标应用留出处理 `Ctrl+Shift+U` 输入法序列的时间。

## 职责边界

负责：
- 按 UTF-8 首字节识别 1–4 字节码点，返回原文本中的非重叠视图。
- 对非法或截断字节，按单字节视图返回，保证不越界、不丢字节。
- 按顺序调用码点回调，并在相邻回调之间等待指定间隔。
- 空文本不产生回调。

不负责：
- 实际键盘事件或 `Ctrl+Shift+U` 序列的生成，这些由 libvirtualhid 负责。
- 目标应用、输入法或桌面环境的状态判断。
- 文本校验、错误恢复、日志或重试。

## 外部操作

- `split_utf8_code_points(text: string_view) -> vector<string_view>`
  - 输入条件：任意字节序列；空文本返回空列表。
  - 输出语义：视图按原顺序排列，拼接后与输入逐字节一致；每个视图为 1–4 字节。
- `type_text_paced(text: string_view, type_code_point: function<void(string_view)>, delay: milliseconds) -> void`
  - 输入条件：`type_code_point` 可调用；`delay` 非负。
  - 输出语义：对 `split_utf8_code_points(text)` 的每个视图调用一次回调；相邻调用之间等待 `delay`；最后一次调用后不再等待。
  - 操作级错误：回调抛出的异常不捕获，向调用方传播。

## 公共类型

无新增自定义类型；使用标准库 `std::string_view`、`std::vector`、`std::function` 与 `std::chrono::milliseconds`。

## 稳定错误

无。非法 UTF-8 不抛出异常，按单字节视图返回。

## 跨文件依赖

本头文件不依赖其他目标代码文件；调用方依赖见 `virtualhid_input.cpp` 契约。

## 整体保证

- 返回视图的拼接结果与输入文本逐字节一致。
- 视图不重叠、按输入顺序排列，每个视图长度为 1–4 字节。
- 截断的多字节序列不会被扩展读取，最多消费到文本末尾。
- `type_text_paced` 对每个视图恰好调用一次回调，不跳过、不合并。
- 空文本时回调调用次数为 0。
- 相邻回调之间的等待次数为 `视图数 - 1`（视图数大于 1 时）。

## 可验证性

- `split_utf8_code_points` 用 ASCII、中文、全角标点、4 字节 emoji、非法首字节和截断序列测试。
- `type_text_paced` 用收集回调测试调用顺序与次数；用 `0ms` 间隔避免测试等待。
