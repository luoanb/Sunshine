# 依赖锁定与本地补丁（`package-lock.cmake`）代码契约

> 文档状态：生效
> 目标代码文件：`package-lock.cmake`
> 所属产品能力：构建与依赖管理
> 上位依据：《代码契约规则》与 [ITR-20261212-001](../iterations/ITR-20261212-001-修复%20Linux%20Unicode%20文本注入乱码.md) 产品变化
> 适用范围：CMake 依赖版本锁定，以及 libvirtualhid 的本地注入节流补丁应用
> 下位产物：构建产物、deb 与契约一致性检查结果
> 变更依据：[`BIN-20261212-001-Linux Unicode 文本注入乱码.md`](../inputs/BIN-20261212-001-Linux%20Unicode%20文本注入乱码.md) · 输入 001–006

## 文件定位

- 文件角色：CMake 依赖锁定脚本，被根构建在配置阶段载入。
- 所属组件：Sunshine 构建系统。
- 核心对象：CPM 依赖声明、libvirtualhid 固定提交、本地补丁路径。
- 协作对象：`CMakeLists.txt`（载入）、`packaging/linux/patches/libvirtualhid-unicode-hex-delay.patch`（补丁）、CPM。

## 作用

把 libvirtualhid 固定在经过验证的提交上，并在配置阶段应用 Unicode 注入节流补丁，使最终构建出的 Sunshine 使用带按键组间延迟的文本注入实现。

## 职责边界

负责：
- 声明 libvirtualhid 的仓库与固定提交。
- 声明本地补丁 `libvirtualhid-unicode-hex-delay.patch`。
- 让补丁应用失败成为构建失败，而不是静默跳过。

不负责：
- libvirtualhid 的内部实现与生命周期。
- 补丁的具体代码内容与运行时行为。
- 其他依赖的版本选择（由各自声明负责）。

## 外部操作

- `CPMDeclarePackage(libvirtualhid, NAME, GIT_REPOSITORY, GIT_TAG, PATCHES)` -> 依赖声明
  - 输入条件：CMake 配置阶段；补丁文件存在。
  - 输出语义：依赖源码被检出到 CPM 源目录，补丁在编译前应用。
  - 操作级错误：补丁缺失或无法应用时 CMake 配置失败。

## 公共类型

不适用；文件只包含 CMake 变量与函数调用。

## 稳定错误

无自定义错误标识；补丁失败由 CPM/CMake 以配置错误终止。

## 跨文件依赖

```yaml contract-dependencies
- target_source: src/platform/virtualhid_input.cpp
  target_contract: docs/new-paradigm/contracts/src/platform/virtualhid_input.cpp.md
  type: data-reference
  required: true
  interaction: 通过 libvirtualhid 的 type_text 实现，间接为 unicode() 提供按组节流的按键注入
  failure: 补丁未应用时构建失败，不会产出缺少节流的二进制
```

## 整体保证

- libvirtualhid 固定在 `bef56cead609cb5d181c85cf20f4f521f70061f2`，不随上游 master 漂移。
- 补丁在每次干净配置时应用且仅应用一次；补丁失败时构建失败。
- 补丁不改变其他依赖的版本或编译选项。
