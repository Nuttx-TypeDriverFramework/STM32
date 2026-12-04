namespace ST.STM32.STM32H7.STM32H723;

internal static class H723HalRoutes
{
    internal const int ExtIrqCount = 164;
    internal const uint CacheLineBytes = 32;
    internal const uint AxiSramBytes = 320 * 1024;

    internal static readonly IReadOnlyDictionary<string, (uint Id, uint RegisterBase, int Irq, int Rx, int Tx, bool Apb2)> Uarts =
        new Dictionary<string, (uint, uint, int, int, int, bool)>(StringComparer.Ordinal)
        {
            ["USART1"]  = (1,  0x40011000u, 37,  41,  42,  true),
            ["USART2"]  = (2,  0x40004400u, 38,  43,  44,  false),
            ["USART3"]  = (3,  0x40004800u, 39,  45,  46,  false),
            ["UART4"]   = (4,  0x40004C00u, 52,  63,  64,  false),
            ["UART5"]   = (5,  0x40005000u, 53,  65,  66,  false),
            ["USART6"]  = (6,  0x40011400u, 71,  71,  72,  true),
            ["UART7"]   = (7,  0x40007800u, 82,  79,  80,  false),
            ["UART8"]   = (8,  0x40007C00u, 83,  81,  82,  false),
            ["UART9"]   = (9,  0x40011800u, 155, 116, 117, true),
            ["USART10"] = (10, 0x40011C00u, 156, 118, 119, true),
        };

    internal const uint Lpuart1Base = 0x58000C00u;
    internal const int Lpuart1Irq = 142;

    internal static readonly IReadOnlyDictionary<string, (uint Id, uint RegisterBase, int Irq, int? Rx, int? Tx, string BusGroupMacro, ulong BusGroupVal, string BusPeriphMacro, ulong BusPeriphVal, string PeriphClkMacro, ulong PeriphClkVal)> Spis =
        new Dictionary<string, (uint, uint, int, int?, int?, string, ulong, string, ulong, string, ulong)>(StringComparer.Ordinal)
        {
            ["SPI1"] = (1u, 0x40013000u, 35, 37, 38, "STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_SPI1", 4096UL, "RCC_PERIPHCLK_SPI1", 4096UL),
            ["SPI2"] = (2u, 0x40003800u, 36, 39, 40, "STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_SPI2", 16384UL, "RCC_PERIPHCLK_SPI2", 4096UL),
            ["SPI3"] = (3u, 0x40003C00u, 51, 61, 62, "STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_SPI3", 32768UL, "RCC_PERIPHCLK_SPI3", 4096UL),
            ["SPI4"] = (4u, 0x40013400u, 84, 83, 84, "STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_SPI4", 8192UL, "RCC_PERIPHCLK_SPI4", 8192UL),
            ["SPI5"] = (5u, 0x40015000u, 85, 85, 86, "STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_SPI5", 1048576UL, "RCC_PERIPHCLK_SPI5", 8192UL),
            ["SPI6"] = (6u, 0x58001400u, 86, null, null, "STM32H7_LL_BUS_APB4_GRP1", 9UL, "LL_APB4_GRP1_PERIPH_SPI6", 32UL, "RCC_PERIPHCLK_SPI6", 16384UL),
        };

    internal static readonly IReadOnlyDictionary<string, (uint Id, uint RegisterBase, int Irq, uint IdmaMasterId, string BusGroupMacro, ulong BusGroupVal, string BusPeriphMacro, ulong BusPeriphVal, string PeriphClkMacro, ulong PeriphClkVal)> Sdmmcs =
        new Dictionary<string, (uint, uint, int, uint, string, ulong, string, ulong, string, ulong)>(StringComparer.Ordinal)
        {
            ["SDMMC1"] = (1u, 0x52007000u, 49,  PartSelection.Sdmmc1IdmaMasterId, "STM32H7_LL_BUS_AHB3_GRP1", 3UL, "LL_AHB3_GRP1_PERIPH_SDMMC1", 0x00010000UL, "RCC_PERIPHCLK_SDMMC", 0x00010000UL),
            ["SDMMC2"] = (2u, 0x48022400u, 124, PartSelection.Sdmmc2IdmaMasterId, "STM32H7_LL_BUS_AHB2_GRP1", 2UL, "LL_AHB2_GRP1_PERIPH_SDMMC2", 0x00000200UL, "RCC_PERIPHCLK_SDMMC", 0x00010000UL),
        };

    internal static readonly IReadOnlyDictionary<string, (uint Id, uint RegisterBase, string RegisterBaseMacro, int Irq, string IrqMacro, byte MaxDeviceEndpoints, byte MaxHostChannels, ushort FifoWords, bool HasEmbeddedFsPhy, bool HasUlpiPhy, uint DmaMasterId, string BusGroupMacro, ulong BusGroupVal, string BusPeriphMacro, ulong BusPeriphVal, string UlpiBusPeriphMacro, ulong UlpiBusPeriphVal, string PeriphClkMacro, ulong PeriphClkVal, string SignalPrefix)> Usbs =
        new Dictionary<string, (uint, uint, string, int, string, byte, byte, ushort, bool, bool, uint, string, ulong, string, ulong, string, ulong, string, ulong, string)>(StringComparer.Ordinal)
        {
            ["USB1_OTG_HS"] = (
                1u, 0x40040000u, "USB1_OTG_HS_PERIPH_BASE", 77, "OTG_HS_IRQn",
                9, 16, 1024, true, true, PartSelection.Usb1OtgHsDmaMasterId,
                "STM32H7_LL_BUS_AHB1_GRP1", 1UL,
                "LL_AHB1_GRP1_PERIPH_USB1OTGHS", 0x02000000UL,
                "LL_AHB1_GRP1_PERIPH_USB1OTGHSULPI", 0x04000000UL,
                "RCC_PERIPHCLK_USB", 0x00040000UL,
                "USB_OTG_HS"),
        };

    internal static readonly (uint RegisterBase, int Irq, string BusGroupMacro, ulong BusGroupVal, string BusPeriphMacro, ulong BusPeriphVal, string PeriphClkMacro, ulong PeriphClkVal) Fmc =
        (0x52004000u, 48, "STM32H7_LL_BUS_AHB3_GRP1", 3UL, "LL_AHB3_GRP1_PERIPH_FMC", 0x00001000UL, "RCC_PERIPHCLK_FMC", 0x01000000UL);

    internal static readonly int[][] DmaStreamIrqs =
    [
        [11, 12, 13, 14, 15, 16, 17, 47],
        [56, 57, 58, 59, 60, 68, 69, 70],
    ];
}
