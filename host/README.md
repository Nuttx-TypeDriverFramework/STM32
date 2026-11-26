# STM32H7 设备树与主机导出

板在设备树中选择一次完整芯片料号（位于对应的子系列目录，例如 `devicetree/STM32H7/<SubSeries>/`），随后通过 `chip.USART1`、`chip.PA9` 和 `chip.DMA1.Stream0` 引用该芯片料号自己的外设、引脚和 DMA 流。

| 目录 / 文件（相对 H7 模块） | 定义内容 |
| --- | --- |
| `devicetree/STM32H7/STM32H7.cs` | H7 系列各 CMSIS 头共有且 HAL 实例符号一致的外设基线 |
| `devicetree/STM32H7/<SubSeries>/` | 子系列增量外设、时钟计划、引脚复用表及各封装完整料号 |
| `devicetree/vendor/<SubSeries>/` | ST 原始封装 XML 和许可证，引脚物理位置及信号由 Host 直接读取 |
| `host/GeneratedHal.g.cs` | 从配套 STM32H7xx HAL 生成的通用外设初始化强类型选项 |
| `host/<SubSeries>/` | 子系列中断号、DMA 请求号、寄存器基址路由表与子系列单测 |
| `host/export/` | 系列中立 C/H 生成器（导出 `stm32h7_config.h` 与 `platform_description.c`，芯片中立的 `product_profile.h` 由内核侧 `CSConfig.Runtime` 统一生成） |
| `host/Stm32H7Host.csproj` | 编译上述 C# 并将封装 XML 嵌入主机程序集 |

以下命令在 H7 模块目录运行：

```powershell
dotnet build host/Stm32H7Host.csproj
python host/tools/test_selected_parts.py
python host/tools/import_pins.py --physical <PART_NUMBER> 101
dotnet run --project host/tools/Stm32H7Codegen.csproj -- generate --compiler arm-none-eabi-gcc --part <CMSIS_PART_DEFINE>
```
