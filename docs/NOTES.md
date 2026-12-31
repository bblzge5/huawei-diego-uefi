# 实验记录

## 实机与模拟器

| 版本 | 观察 |
| --- | --- |
| v2 | 实机 EDK II Shell 执行 ver 后返回提示符 |
| v5–6 | 低速重新识别 eMMC，校验 GPT 和连续读取，打开原有 FAT16 根目录。没有执行其中的文件 |
| v9 | 引入最小 ACPI 表。微软启动程序在纯 FAT 设备路径上返回 EFI_INVALID_PARAMETER |
| v10–12 | 加入虚拟 GPT。直接发送大 boot 包会退回原厂 Fastboot，改成分两次传输后出现 Windows 标志。测试者随后报告地址 0xA8001F9C |
| v13 | 加入 CPU 架构协议。实机出现旋转动画，测试者确认到达 X: 盘命令提示行 |
| v14 | ACPI PNP0D40 匹配 sdbus.inf。控制器启动失败，Code 10，0xC00000A3。未列出固定磁盘 |
| v15 | 读完 GPT 后低速单线 CMD0 交接。WinPE 两次检查仍为 Code 10，未列出固定磁盘 |
| v16 | 调整 HC_MODE bit 13 和 Vendor bit 1。WinPE 的 SDHost 与 DiskDrive 列表均为空，SAN Policy 为 Offline All |
| v17 | 交接阶段 CMD0 完成检查失败，未发布 SDH1 |
| v18 | CMD0 完成，PNP0D40 可见，SDHost 启动失败，未列出固定磁盘 |
| v19 | 增加不可移除子节点，WinPE 仍报 Code 10、0xC00000A3，未列出固定磁盘 |
| v20 | 交接成功，卡检测对照被跳过，SDHost 仍报 Code 10、0xC00000A3，无固定磁盘 |

v16 的事件 411 查询返回 50，当前环境不支持这次查询。该返回值不能代替控制器错误码。固件只在主 GPT 和控制器交接检查通过后发布 SDH1。本次没有取得固件阶段的寄存器记录，无法确认节点缺失的原因。下一步先核对 SD ready 和 SD stage，再判断是否需要检查 Windows 枚举。没有确认 Windows 能读写内置 eMMC。

v12 该地址对应这版 DXE Core 的间接函数指针读取，偏移与 SetMemoryAttributes 一致。模拟器对照显示 v12 对应的 CPU 协议指针为零，v13 已注册。没有完整的 v12 实机异常寄存器记录，根因仍属推断。

构建目标后可用带 Unicorn 和 Capstone 的 Python 运行 sim6.py 或 sim13.py。模拟器用于调试早期流程。v6 使用合成存储，v13 使用模拟 PSCI 应答。v13 的模拟运行在切换 TCR_EL1 时停于 0xA7D0289C，不能用它证明 Windows 已启动。请区分实机与模拟器结果。

## v20 · SDCC1 卡检测对照

实机 TAG 为 `R1S0302F2W1T0H00P0V4D02B01F80000A01F80000X00008007K342DC8B2L0`。PNP0D40 可见，sdbus.inf 匹配后启动失败，SD 查询返回 1，DiskPart 为 Offline All。R1/T0 表示进入 detect20 后未写入 0xC0。A 和 L 沿用 B 和 P 的初值。已记录的前置条件均满足，剩余候选为 0x34 或 0x38 非零，或 0x30 与 0xFFFF8000 按位与后非零。需记录原值和跳过原因，卡检测切换对 Windows 的影响仍未验证。

v19 读完 GPT 后的 Present State 为 0x01F80000。v20 仅在 GPT 与交接成功、状态匹配、主机中断已屏蔽且无待处理电源请求等条件满足时，用 [SDHCI 3.0 Host Control 1](https://ercankoclar.com/wp-content/uploads/2017/11/SD-Specifications-Part-A2-SD-Host-Controller-Simplified-Specification.pdf) 的 bit 7、6 临时选择“已插入”测试电平。仅适用于这台板载 eMMC 的诊断。没有改写能力、电压或介质。主机复位或驱动重写寄存器可能使设置失效。

DGO0020 的 T0 表示未尝试，T1 表示固件采样时插入且稳定，T2 表示已恢复，T3 表示恢复检查失败并隐藏 SDH1。H、A 是恢复前的控制字节和总线样本，B 为测试前状态。V、X、K 是主机版本、扩展能力和基本能力。P、L 为电源请求低四位。R1 仅表示允许发布控制器。模拟命令为 `python sim20.py normal`，其他场景为 ignored、unsafe、early、bad、error、timeout。

## v19 · 内置设备描述

实机 TAG 为 `R1S0302F2W1I00000001C0087B01F80000G01F80000E01F80000K342DC8B2`。PNP0D40 查询返回 0，sdbus.inf 匹配后控制器启动失败，SD 查询返回 1，DiskPart 为 Offline All，未列出固定磁盘。G、B、E 均为 0x01F80000，读完 GPT 时卡检测位已经为零。按 SDHCI 3.0 解码，K 的槽类型为可移除，需复核主机版本及 Windows 接管后的状态。此次结果未证明槽类型是故障原因。

以 v18 为基线，按 [Windows 的 SD 主控制器与设备说明](https://learn.microsoft.com/en-us/windows-hardware/drivers/bringup/other-acpi-namespace-objects#sd-host-controllers-and-devices) 在 SDH1 下增加 EMMC，试用槽 0、功能 0（_ADR=0），声明不可移除（_RMV=0）。保留原主中断与通用驱动匹配，未添加虚构 GPIO。子节点描述本身不能证明 Windows 已读到 eMMC。

DGO0019 在 v18 的字段后追加 G、E、K。按 G、B、E 的顺序比较读完 GPT、CMD0 完成检查、清中断后三次 Present State。K 为读完 GPT 后的能力寄存器。F1 表示未进入交接，G、E、K 的零值为占位。运行 `python sim19.py normal` 或将 normal 换成 early、bad、error、timeout，验证模拟 ACPI 表与发布条件。

## v18 · CMD0 中断诊断

实机 TAG 为 `R1S0302F2W1I00000001C0087B01F80000`。固件已校验主 GPT 并通过交接。WinPE 匹配 sdbus.inf，仍报 Code 10、0xC00000A3，SD 查询返回 1，DiskPart 为 Offline All 且无固定磁盘。固件快照中 Present State 的 bit 16–18 均为 0，其与 Windows 启动失败的关系尚未验证。

撤销 v17 对 HC_MODE bit 13 的额外写入。DGO0018 的实例标识按十六进制记录 R（发布条件）、S（阶段）、F（首次初始化为 1，交接为 2）、W（未采样为 0，完成为 1，错误中断为 2，轮询耗尽为 3）、I（中断状态）、C（时钟控制）和 B（总线现态）。R1 仅允许固件发布 SDH1，Windows 的识别结果需另查。

构建 diag18 后运行 `python sim18.py normal` 检查正常路径。依次将参数改为 early、bad、error、timeout 可模拟首次 CMD0 出错、GPT 校验失败、交接 CMD0 报错和轮询超时。模拟数据不代表真机结果。

## v17 实测与诊断设计

WinPE 读到 DGO0017 的 R0S0301。主 GPT 检查通过后，交接阶段 CMD0 的完成检查失败，固件未发布 SDH1。DiskPart 显示 Offline All，未列出固定磁盘。下一步需在清除中断前采集状态，区分错误中断与轮询耗尽。

沿用 v15 低速交接，单独测试 HC_MODE bit 13。若读回与写入前完全相同，继续原交接流程。出现非预期变化则停止发布 SDH1。新增无资源的诊断设备 DGO0017，将状态编码到 ACPI 实例标识中。R 表示是否允许发布控制器，S 为阶段，H 与 A 为 HC 前后低 16 位，V 为 Vendor，P 为电源状态低 4 位。它本身不提供存储访问能力。

## 后续验证

1. 验证输入和显示，记录能否实际执行 ver。请勿仅凭 X: 提示行推断键盘可用。
2. 继续实现 CPU 内存属性变更、中断和定时器。当前仅支持已有写回映射等有限功能，其他请求可能返回 EFI_UNSUPPORTED。
3. 核对 ACPI 表与实际外围设备。v6 的 UEFI Block I/O 不能替代 Windows 存储驱动。
4. 保持 eMMC 只读，先在内存中验证重启后的可重复性。未验证完整 Windows 的安装、持久化或日常使用。
