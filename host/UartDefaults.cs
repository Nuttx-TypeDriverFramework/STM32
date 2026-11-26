using ST.STM32.STM32H7.Hal;

namespace ST.STM32.STM32H7.Host;

public static class UartDefaults
{
    public const uint RxRingBytes = 256;
    public const uint RxChunkBytes = 64;
    public const uint PacketSlots = 2;
    public const uint PacketBytes = 64;
    public const uint SessionSlots = 1;
    public const uint RequestSlots = 4;
    public const uint Subscribers = 4;
    public const uint CopyTxBytes = 256;
    public const uint RxEvents = 8;

    public static UartInit Line(uint baud) => new()
    {
        BaudRate = baud,
        WordLength = UartWordLengthChoice.UART_WORDLENGTH_8B,
        StopBits = UartStopBitsChoice.UART_STOPBITS_1,
        Parity = UartParityChoice.UART_PARITY_NONE,
        Mode = UartModeChoice.UART_MODE_TX_RX,
        HwFlowCtl = UartHwFlowCtlChoice.UART_HWCONTROL_NONE,
        OverSampling = UartOverSamplingChoice.UART_OVERSAMPLING_16,
        OneBitSampling = UartOneBitSamplingChoice.UART_ONE_BIT_SAMPLE_DISABLE,
        ClockPrescaler = UartClockPrescalerChoice.UART_PRESCALER_DIV1
    };
}
