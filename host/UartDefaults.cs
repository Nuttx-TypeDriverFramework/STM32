using ST.STM32.STM32H7.Hal;

namespace ST.STM32.STM32H7.Host;

public static class UartDefaults
{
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
