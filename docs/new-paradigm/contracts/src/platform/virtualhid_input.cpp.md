# Sunshine Linux 虚拟输入实现（`virtualhid_input.cpp`）代码契约

> 文档状态：生效
> 目标代码文件：`src/platform/virtualhid_input.cpp`
> 所属产品能力：Linux 虚拟输入（鼠标、键盘、手柄、触摸、笔与文本注入）
> 上位依据：《代码契约规则》与 [ITR-20261212-001](../../../../iterations/ITR-20261212-001-修复%20Linux%20Unicode%20文本注入乱码.md) 产品变化
> 适用范围：libvirtualhid 后端的输入上下文、设备转发与 Unicode 文本注入
> 下位产物：对应实现、单元测试、deb 与契约一致性检查结果
> 变更依据：[`BIN-20261212-001-Linux Unicode 文本注入乱码.md`](../../../../inputs/BIN-20261212-001-Linux%20Unicode%20文本注入乱码.md) · 输入 001–005

## 文件定位

- 文件角色：Sunshine Linux 平台输入的实现文件，把 Moonlight 输入语义落到 libvirtualhid 虚拟设备。
- 所属组件：Sunshine Linux 平台输入（libvirtualhid 后端）。
- 核心对象：`input_context_t`、`client_context_t`、虚拟手柄/鼠标/键盘/触摸屏/笔，以及 UTF-8 文本注入请求。
- 协作对象：`virtualhid_input.h`（声明）、`virtualhid_text.h`（码点拆分与节流）、libvirtualhid、Sunshine 配置与日志。

## 作用

创建并维护 libvirtualhid 的虚拟输入设备，把客户端送来的手柄、鼠标、键盘、触摸、笔和文本事件转发到宿主机；其中非 ASCII 文本按码点逐个注入并在码点之间留出间隔，避免目标应用的输入法序列失步。

## 职责边界

负责：
- 创建/刷新键盘、鼠标、触摸屏、笔和手柄上下文。
- 选择手柄配置、分配/重绑/释放手柄，并转发手柄状态、触摸、运动和电量。
- 转发鼠标移动、绝对定位、按键、垂直/水平滚动。
- 转发键盘按键事件与 UTF-8 文本事件。
- 在文本注入时按码点拆分，逐码点调用 libvirtualhid 的 `type_text`，码点之间等待固定间隔。
- 把 libvirtualhid 的失败写入 Sunshine 日志，不中断输入会话。
- 提供平台输入接口的 `platf::` 包装与测试钩子。

不负责：
- 配置文件解析与默认值，这些由 `src/config.*` 负责。
- 协议解析、会话生命周期与网络传输，这些由 Sunshine 输入/流媒体链路负责。
- 目标应用的输入法行为与文本最终呈现。

## 外部操作

- `input_context_t::input_context_t()` / `(lvh::BackendKind)`：创建运行时、键盘和鼠标。
- `input_context_t::refresh_keyboard() -> void`
- `input_context_t::refresh_mouse() -> void`
- `input_context_t::refresh_mouse(desktop: PointerViewport, viewport: PointerViewport) -> void`
- `input_context_t::update_mouse_viewport(touch_port: touch_port_t) -> void`
- `client_context_t::client_context_t(input: input_context_t&)`：创建按客户端触摸屏/笔。
- `alloc_gamepad(context, id, metadata, feedback_queue) -> int`
- `rebind_gamepad(context, id, feedback_queue) -> int`
- `free_gamepad(context, nr) -> void`
- `gamepad_update / gamepad_touch / gamepad_motion / gamepad_battery(...) -> void`
- `has_gamepad(context, nr) -> bool`
- `move_mouse / abs_mouse / button_mouse / scroll / hscroll(...) -> void`
- `keyboard_update(context, modcode, release, flags, extended) -> void`
- `unicode(context, utf8, size) -> void`：把 UTF-8 文本按码点逐个交给键盘；空文本、空指针或无键盘时不做任何事。
- `touch_update / pen_update(...) -> void`
- `platf::unicode(input, utf8, size)`、`platf::keyboard_update(...)` 等平台包装：转发到对应 `input_context_t`。
- `allocate_client_input_context / freeInput`：客户端输入上下文生命周期。

## 公共类型

- `input_context_t`：全局虚拟输入上下文（运行时、键盘、鼠标、手柄槽位）。
- `client_context_t`：按客户端的触摸屏/笔上下文。
- 二者形状以 `virtualhid_input.h` 为准，本文件只实现其行为。

## 稳定错误

无。缺少上下文、键盘或被禁用的设备时按无操作处理；libvirtualhid 返回失败时记录 warning，不抛出、不终止会话。

## 跨文件依赖

```yaml contract-dependencies
- target_source: src/platform/virtualhid_text.h
  target_contract: docs/new-paradigm/contracts/src/platform/virtualhid_text.h.md
  type: synchronous-call
  required: true
  interaction: unicode() 调用 type_text_paced() 拆分码点并按间隔逐码点注入
  failure: 文本拆分或回调异常按调用方传播，不静默吞掉文本
```

`virtualhid_input.h` 是同一实现的编译期声明，不构成对外行为依赖，未单列。

## 整体保证

- `unicode` 按输入顺序转发每个码点，每个码点恰好一次 `type_text` 调用，不跳过、不合并、不改写。
- 相邻码点之间的注入间隔不少于配置的固定间隔；空文本不调用 `type_text`。
- 非文本输入路径的行为与修复前一致，不因文本节流改变鼠标、键盘或手柄的语义。
- 缺少虚拟键盘时文本注入静默跳过，不影响其他输入。
- libvirtualhid 的失败只记录日志，不传播为异常或会话中断。
- 文本注入不等待目标应用返回，不读取或修改目标应用文本状态。
