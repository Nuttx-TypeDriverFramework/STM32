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

    internal static readonly int[][] DmaStreamIrqs =
    [
        [11, 12, 13, 14, 15, 16, 17, 47],
        [56, 57, 58, 59, 60, 68, 69, 70],
    ];
}
