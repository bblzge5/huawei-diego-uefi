# 实验记录

## 实机与模拟器

| 版本 | 观察 |
| --- | --- |
| v2 | 实机 EDK II Shell 执行 ver 后返回提示符 |
| v5–6 | 低速重新识别 eMMC，校验 GPT 和连续读取，打开原有 FAT16 根目录。没有执行其中的文件 |
| v9 | 引入最小 ACPI 表。微软启动程序在纯 FAT 设备路径上返回 EFI_INVALID_PARAMETER |
| v10–12 | 加入虚拟 GPT。直接发送大 boot 包会退回原厂 Fastboot，改成分两次传输后出现 Windows 标志。测试者随后报告地址 0xA8001F9C |
| v13 | 加入 CPU 架构协议。实机出现旋转动画，测试者确认到达 X: 盘命令提示行 |

v12 该地址对应这版 DXE Core 的间接函数指针读取，偏移与 SetMemoryAttributes 一致。模拟器对照显示 v12 对应的 CPU 协议指针为零，v13 已注册。没有完整的 v12 实机异常寄存器记录，根因仍属推断。

构建目标后可用带 Unicorn 和 Capstone 的 Python 运行 sim6.py 或 sim13.py。模拟器用于调试早期流程。v6 使用合成存储，v13 使用模拟 PSCI 应答。v13 的模拟运行在切换 TCR_EL1 时停于 0xA7D0289C，不能用它证明 Windows 已启动。请区分实机与模拟器结果。

## 后续验证

1. 验证输入和显示，记录能否实际执行 ver。请勿仅凭 X: 提示行推断键盘可用。
2. 继续实现 CPU 内存属性变更、中断和定时器。当前仅支持已有写回映射等有限功能，其他请求可能返回 EFI_UNSUPPORTED。
3. 核对 ACPI 表与实际外围设备。v6 的 UEFI Block I/O 不能替代 Windows 存储驱动。
4. 保持 eMMC 只读，先在内存中验证重启后的可重复性。未验证完整 Windows 的安装、持久化或日常使用。
