# Huawei Enjoy 6S (diego) · ARM64 UEFI

**v20 · Storage diagnostics** — Firmware handoff diagnostics for the internal eMMC. Source only. No Windows installation has been achieved.

华为畅享 6S（DIG-L21HN，MSM8940，3 GiB）单机实测。v20 固件通过主 GPT 校验和 CMD0 交接，因前置检查未通过而跳过卡检测切换。WinPE 找到控制器，但启动失败，未识别内置 eMMC。详见 [版本对照与已知问题](docs/NOTES.md)。提供 v6、v13、v16、v17、v18、v19 和 v20 七个构建目标。

| 目标 | 实测进展 | 限制 |
| --- | --- | --- |
| v20 · 卡检测对照 | WinPE 完成探测，R1/T0，未写入测试位 | SDHost 仍报 Code 10、0xC00000A3，无固定磁盘 |
| v19 · 板载设备描述 | WinPE 完成探测，三次卡检测快照一致 | SDHost 仍报 Code 10、0xC00000A3，无固定磁盘 |
| v18 · 内置 eMMC 诊断 | WinPE 完成探测，PNP0D40 可见 | sdbus.inf 报 Code 10、0xC00000A3，未列出固定磁盘 |
| v17 · 固件标签 | WinPE 读到 R0/S0301，未发布 SDH1 | 未列出固定磁盘 |
| v16 · 控制器模式 | WinPE 完成探测，SDHost 和 DiskDrive 列表为空 | 未列出固定磁盘 |
| v13 · Windows 10 ARM64 PE | 208 MiB FAT32 内存盘、虚拟 GPT、微软启动管理器、WinPE 命令提示行 | 未验证键盘、触摸、USB、网络或 Windows 下的 eMMC。没有安装到内置存储 |
| v6 · EDK II Shell | SDCC1 只读、GPT 校验、54 个分区记录、boot 前 512 KiB CRC、FAT16 根目录 | 只映射选定的分区。未实现写入 |

## 目录

- [firmware](firmware/) 包含板级启动、ACPI 和 SDCC1 固件源码。文件编号可能早于引用它的版本。
- [winpe](winpe/) 生成诊断脚本、FAT 内存盘和分段启动文件。
- [tools](tools/) 包含编译、字体和镜像打包工具。
- [tests](tests/) 提供离线模拟与校验脚本。
- [docs](docs/NOTES.md) 记录各版实机结果和限制。

仅收录有实机记录的构建目标。实测范围以表格为准。目录整理后的构建脚本和模拟工具在电脑上运行，重新生成的镜像未单独上机。

## 使用边界

仓库只提供移植代码。引导镜像使用本机固定的内存地址、面板参数和 DTB 偏移。其他机型、其他 boot 镜像或 lk2nd 版本可能导致黑屏、重启或内存损坏。**不要用 TWRP 刷入，也不要把实验镜像写入 boot、recovery 或引导分区。** 运行前应已有可靠的本机备份、恢复手段和适配的 lk2nd。本文不涉及解锁、刷入 lk2nd 或重新分区。

## 构建

从仓库根目录运行 build.ps1。脚本将各目录文件复制到 out/ 后构建，产物也在 out/。重复构建同一诊断目标前先移走 out/DiagXX。下文模拟及临时启动命令均在 out/ 下运行。

在 Windows PowerShell 7 下使用 Zig 0.13.0、Python 3、Node.js、System.Drawing 和 Consolas。先准备本地 inputs 目录。路径均相对仓库根目录。

| 本地输入 | 来源和要求 |
| --- | --- |
| inputs/MdePkg/Include | [TianoCore EDK II](https://github.com/tianocore/edk2) 的 MdePkg 头文件，保留 AArch64 子目录 |
| inputs/AAVMF_CODE.no-secboot.fd | Debian qemu-efi-aarch64 2025.02-8+deb13u1 的 usr/share/AAVMF 内文件，SHA256 为 5d3147294c56ce8cb636c57c181776a89bc7ba254274c35698dc5795758052d3。模块位置与入口绑定此构建 |
| inputs/boot-original.img | 自行备份的兼容 Android boot 镜像。pack 脚本从偏移 10572828 取 252517 字节的 diego DTB。务必先核对硬件与布局 |
| inputs/lk2nd-msm8952.img | v6 或单独生成测试用板级描述时需要。[lk2nd 23.1](https://github.com/msm8916-mainline/lk2nd/releases) 的 msm8952 构建，build-diego.cjs 会校验 SHA256 并产生本地副本 |
| inputs/Media | v13、v16、v17、v18、v19 和 v20 需要用户按许可从 [Microsoft Windows ADK 的 WinPE 加载项](https://learn.microsoft.com/windows-hardware/get-started/adk-install) 准备 Windows 10 2004 ARM64 文件，见下方 |
| inputs/wimtools/wimlib-imagex.exe | v16、v17、v18、v19 和 v20 需要 [wimlib](https://wimlib.net/) 的 Windows 工具及其运行依赖。主机 Python 还需能加载 offreg.dll |

~~~text
inputs/Media/
  EFI/Boot/bootaa64.efi
  EFI/Microsoft/Boot/BCD
  Boot/boot.sdi
  sources/boot.wim
~~~

使用 ARM64 版本。实测 boot.wim 为 206333411 字节，较大的版本可能装不下。构建时不要并行运行两个目标，它们复用中间文件。

~~~powershell
./build.ps1 winpe
# v16 内置 eMMC 诊断
./build.ps1 diag16
# v17 使用单独的 Diag17 输出目录
./build.ps1 diag17
./build.ps1 diag18
./build.ps1 diag19
./build.ps1 diag20
# 或单独构建 eMMC 只读目标
./build.ps1 emmc
~~~

可通过 -Python 和 -Zig 指定工具的绝对路径。构建脚本只在电脑生成文件，不操作手机。时间戳会影响输出哈希。实机运行的是整理前的对应构建。

v16 需要全新的 Diag16 输出目录。再次构建时先移走旧的 Diag16。diag16.py 从输入 WIM 的索引 1 提取 SYSTEM，在副本中设置 Offline All 和 NoAutoMount，注入自动诊断脚本。离线策略不能替代硬件写保护。verify16.py 核对配对文件和打包内容。模拟可选用 Unicorn 与 Capstone，运行 python sim16.py normal、python sim16.py reject 或 python sim16.py bad。仅在刚构建完 v16 的目录运行，模拟不能验证 Windows 实机驱动。

v17 的准备和验证方式相同，脚本与输出目录中的 16 换成 17。board17.c 复用 sd15.h，acpi17.h 增加 DGO0017。模拟使用合成数据。请勿提交 inputs、Diag16、Diag17、Diag18、Diag19、Diag20 或编译输出。

## 在已适配的测试机上临时启动

确认屏幕为 lk2nd Fastboot，核对设备序列号以及 product 为 lk2nd-msm8952。白底华为 Fastboot 不适用。只连接目标手机。在使用相同板级构建和内存布局的前提下，选择一个目标。

~~~powershell
# v20。两条命令之间不要重启
fastboot stage stage20.bin
if ($LASTEXITCODE -eq 0) { fastboot boot diego-winpe-v20.img }

# v19。两条命令之间不要重启
fastboot stage stage19.bin
if ($LASTEXITCODE -eq 0) { fastboot boot diego-winpe-v19.img }

# v18。两条命令之间不要重启
fastboot stage stage18.bin
if ($LASTEXITCODE -eq 0) { fastboot boot diego-winpe-v18.img }

# v17。两条命令之间不要重启
fastboot stage stage17.bin
if ($LASTEXITCODE -eq 0) { fastboot boot diego-winpe-v17.img }
~~~

~~~powershell
# v16。两条命令之间不要重启
fastboot stage stage16.bin
if ($LASTEXITCODE -eq 0) { fastboot boot diego-winpe-v16.img }
~~~

~~~powershell
# v13。两条命令之间不要重启
fastboot stage stage12.bin
if ($LASTEXITCODE -eq 0) { fastboot boot diego-winpe-v13.img }
~~~

~~~powershell
# v6。独立实验，不需要 WinPE 文件
fastboot boot diego-emmc-v6.img
~~~

v13 先传 16 MiB 填充和 208 MiB 内存盘，再启动小镜像。在 DXE 重用缓冲区之前，入口从 0xA1100000 复制到 0x43600000，并校验整盘 CRC。这里依赖该版 lk2nd 的具体下载缓冲区行为。重启会退出临时引导环境。v6 的 boot 校验值依赖测试机上特定的 lk2nd，其他构建可能不匹配。

## 源码导航

- build.ps1 串联四条构建路径。文件名中的数字表示各组件沿用的实验版本。
- v16 从 start14.S 进入。board16.c、sd16.h、acpi14.h 负责控制器交接和 ACPI 节点发布。fat16.py 生成 FAT32 内存盘，stage16.py 生成配套传输文件。
- v13 从 start12.S、import12.inc 进入，image7.py 与 fv.py 组装 EDK II 模块。board13.c 注册平台服务，cpu13.h、acpi9.h、gop10.h 分别处理 CPU、硬件表和显示。
- fat11.py、stage12.py 制作内存盘。winram12.h、join12.inc、part10.h 实现只读访问和虚拟 GPT。v13 不挂载手机 eMMC。
- v6 使用 board6.c、emmc6.h、identify.h、storage6.h。低速重新识别解决了 lk2nd 退出后的控制器状态问题。
- [移植记录与待验证项](docs/NOTES.md) 包含模拟测试限制和排错线索。

## 参与和来源

欢迎提交复现结果或补丁。请注明机型、板级版本、最后一行画面及能否复现。请先遮盖序列号、分区 GUID 和其他个人信息。不要上传原始设备树、个人备份或微软文件。

相关上游包括 [lk2nd](https://github.com/msm8916-mainline/lk2nd)、[EDK II](https://github.com/tianocore/edk2) 和 [同平台 OPPO A57 移植参考](https://github.com/Max1937/uefi-on-oppo-a57)。上游组件、字体、手机固件及 Windows 文件均需自行取得并遵守各自条款。本项目与华为、微软无隶属关系。
