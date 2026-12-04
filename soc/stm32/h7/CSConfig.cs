using CSConfig.Runtime;

namespace ST.STM32.STM32H7.ConfigDescriptions;

internal sealed class Stm32H7DriversMenu : Menu
{
    public Config<bool> Stm32h7Uart { get; private set; } = null!;
    public Config<bool> Stm32h7Spi { get; private set; } = null!;
    public Config<bool> Stm32h7Sdmmc { get; private set; } = null!;
    public Config<bool> Stm32h7UsbDevice { get; private set; } = null!;
    public Config<bool> Stm32h7FmcSdram { get; private set; } = null!;
    public Config<bool> Stm32h7UartDebug { get; private set; } = null!;
    public Config<bool> Stm32h7SpiDebug { get; private set; } = null!;
    public Config<bool> Stm32h7SdmmcDebug { get; private set; } = null!;

    internal Stm32H7DriversMenu()
    {
        if (Symbols.TypedDriverFramework.Value)
        {
            Stm32h7Uart = this.Config<bool>("STM32H7_UART")
                .Default(false);

            Stm32h7Spi = this.Config<bool>("STM32H7_SPI")
                .Default(false);

            Stm32h7Sdmmc = this.Config<bool>("STM32H7_SDMMC")
                .Default(false);

            Stm32h7UsbDevice = this.Config<bool>("STM32H7_USB_DEVICE")
                .Default(false);

            Stm32h7FmcSdram = this.Config<bool>("STM32H7_FMC_SDRAM")
                .Default(false);

            if (Stm32h7Uart.Value)
            {
                Stm32h7UartDebug = this.Config<bool>("STM32H7_UART_DEBUG")
                    .Prompt("STM32H7 typed UART diagnostic counters")
                    .Default(false)
                    .Help("Optional software tuning flag visible only when STM32H7_UART is included by board.cs.");
            }

            if (Stm32h7Spi.Value)
            {
                Stm32h7SpiDebug = this.Config<bool>("STM32H7_SPI_DEBUG")
                    .Prompt("STM32H7 typed SPI diagnostic counters")
                    .Default(false)
                    .Help("Optional software tuning flag visible only when STM32H7_SPI is included by board.cs.");
            }

            if (Stm32h7Sdmmc.Value)
            {
                Stm32h7SdmmcDebug = this.Config<bool>("STM32H7_SDMMC_DEBUG")
                    .Prompt("STM32H7 typed SDMMC diagnostic counters")
                    .Default(false)
                    .Help("Optional software tuning flag visible only when STM32H7_SDMMC is included by board.cs.");
            }
        }
    }
}
