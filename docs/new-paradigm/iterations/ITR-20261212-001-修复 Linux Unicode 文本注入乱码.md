# ITR-20261212-001 修复 Linux Unicode 文本注入乱码

> 文档状态：生效
> 当前节点：代码交付
> 上位依据：《产品迭代规则》及[愿景](../product/愿景.md)
> 适用范围：Sunshine Linux 向目标应用注入非 ASCII 文本时的失步乱码修复，并构建 deb 安装验证
> 下位产物：`virtualhid_text.h` 与 `virtualhid_input.cpp` 文件级契约、实现、测试、deb 与验收结果
> 原始输入：[`BIN-20261212-001-Linux Unicode 文本注入乱码.md`](../inputs/BIN-20261212-001-Linux%20Unicode%20文本注入乱码.md) · 输入 001–005
> 阻断事项：无
> 可继续位置：人工产品验收：重新从 Quest 粘贴同一段文字两次，核对两次结果与原文一致

## 产品变化

- 目标：通过 Moonlight Quest 粘贴或发送中文、全角标点等非 ASCII 文本时，Sunshine Linux 稳定向目标应用注入正确文字。
- 范围：Sunshine 的 Linux Unicode 文本注入路径，以及为验证所需的构建、打包和安装。
- 非目标：不改变 Moonlight 协议、编码器、安全模型、鼠标/手柄/键盘既有语义；不修复目标应用自身的输入法问题。
- 使用者行为：
  - 长段中文粘贴不再出现 `662f`、`5728` 这类十六进制串。
  - 不再出现方块、乱换行或几个字被合并成一个非法码位。
  - ASCII 与既有输入路径保持可用。
- 约束：
  - 先改 Sunshine 自己的注入调用：按 UTF-8 码点拆分，逐字符调用 `type_text`，字符间加延迟。
  - 延迟初值 5ms；若真机仍有失步，再 fork `libvirtualhid` 改按键级间隔。
  - 修复保持小范围，可回退到当前已安装 deb。
- 可验收条件：
  1. 从 Quest 连续粘贴含中文和全角标点的长文本至少 3 次，目标应用收到正确文字。
  2. 目标文本中不出现十六进制码点、方块、异常换行或吞字。
  3. ASCII、鼠标、手柄、普通键盘输入无回归。
  4. 产出的 deb 可安装，安装后服务可正常启动并串流。
- 产品设计影响：已建立简单[愿景](../product/愿景.md)；术语表、产品边界、产品形态、能力构成尚未建立，本次不适用。

## 重要决定与依据

- [事实] 上游 Linux 注入实现使用 `Ctrl+Shift+U` + 十六进制码点 + Enter；连续注入时序列可能失步。
- [事实] 复现证据：`662f` 是 U+662F“是”，`5728` 是 U+5728“在”；粘贴样本出现多字坍缩为未分配码位。
- [事实] 问题发生在 Sunshine 输入注入层，不是 Moonlight 客户端或目标应用。
- [决定] 基于 `upstream/master`；先修 Sunshine 调用侧，不改协议；失败再下沉到 libvirtualhid。
- [决定] 构建 Linux deb，申请 root 安装，并从 Quest 真机验证。
- 剩余未知：5ms 是否对所有目标应用和输入法都足够；非阻断，按验收结果调整。

## 代码契约输入

| 目标代码文件 | 文件级契约 | 动作 | 影响摘要 | 结果 |
|---|---|---|---|---|
| `src/platform/virtualhid_text.h` | [`virtualhid_text.h.md`](../contracts/src/platform/virtualhid_text.h.md) | 新建 | UTF-8 码点拆分与按码点节流发送 | 生效 |
| `src/platform/virtualhid_input.cpp` | [`virtualhid_input.cpp.md`](../contracts/src/platform/virtualhid_input.cpp.md) | 更新 | `unicode` 改为逐码点节流下发 | 生效 |
| `package-lock.cmake` | [`package-lock.cmake.md`](../contracts/package-lock.cmake.md) | 更新 | 固定 libvirtualhid 版本并应用按键组间延迟补丁 | 生效 |

- 契约结果：三份契约已形成并生效，无阻断。
- 实现诉求：有；构建 deb 并安装验证。

## 交付与验收

- 实际变更：
  - 新增 `src/platform/virtualhid_text.h`：UTF-8 码点拆分与按码点节流发送。
  - 更新 `src/platform/virtualhid_input.cpp`：`unicode()` 改为逐码点调用 `type_text`，码点间隔 5ms。
  - 新增 `tests/unit/platform/test_virtualhid_text.cpp`；更新既有 virtualhid 测试的文本注入调用次数预期。
- 构建与检查：
  - `./scripts/linux_build.sh --step=deps --skip-cuda`、`--step=cmake`、`--step=build`、`--step=package` 均通过。
  - `VirtualHidTextTest` 5/5；`VirtualHid*` 53/53。
  - 全量 `test_sunshine` 在 500s 超时内未完成，结果未知，未记为通过。
  - deb：`build/cpack_artifacts/sunshine_0.0.0-aa15109-dirty_amd64.deb`。
  - 契约总览：生成器返回 `SOURCE_MAPPING_INVALID`（1225 个既有未立约源文件），未生成 `overview.md`；本次两个受影响文件的契约已建立并逐项核对，未扩展为全仓库补约。
- 安装：
  - 旧版本 `2026.914.233613-1+ubuntu26.04` 的二进制与 service 已备份到 `install-backup/`。
  - 已用 `apt-get install --allow-downgrades` 安装新 deb；用户服务 `sunshine` 重启后 active，日志显示 h264_vaapi/hevc_vaapi 可用。
- 剩余风险：
  - 5ms 间隔是否覆盖所有目标应用/输入法，需真机验证；不足时再下沉到 libvirtualhid 做按键级延迟。
  - 新包版本为 `0.0.0-aa15109-dirty`，基于 master；与旧版的功能差异未逐项回归。
  - 全量测试未跑完，属于本次验证的未知项。
- 未完成项：Quest 真机粘贴验收（验收条件 1–4）；fork 提交与推送。

### 修复迭代 2（2026-12-12）

- 新证据：同一段文字两次粘贴结果不同，且都丢失整段字符；出现 `男2f女`（`2f` 为 `/` 的十六进制）与未分配码位 `U+...`。说明仅按码点间延迟不足。
- 根因修正：`type_text` 会一次性提交整个 `Ctrl+Shift+U` 序列，字符之间的 sleep 不能给序列内部的 prefix/digit/suffix 留出处理时间；输入法仍可能吞掉/合并多位十六进制。
- 新变更：
  - 新增 `packaging/linux/patches/libvirtualhid-unicode-hex-delay.patch`，在 `type_text_with_unicode_hex` 的 prefix、每个 hex digit 和 suffix 之间各等待 5ms。
  - `package-lock.cmake` 通过 CPM `PATCHES` 应用该补丁；补丁失败即构建失败。
  - 保留 `virtualhid_input.cpp` 的逐码点 5ms 间隔，作为第二层保护。
- 重新构建与安装：`sunshine_0.0.0-769e71f-dirty_amd64.deb` 已安装；服务 active。
- 验证：`VirtualHidTextTest` 5/5；libvirtualhid 补丁在干净配置中成功应用。
- 未完成项：用户重新粘贴同一段文字两次，确认两次都与原文一致。
