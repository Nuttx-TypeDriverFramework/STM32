// Generated from pinned STM32H723xx HAL/CMSIS. Do not edit.
namespace ST.STM32.STM32H7.Hal;
public sealed class UartInit
{
    public required uint BaudRate { get; init; }
    public required UartWordLengthChoice WordLength { get; init; }
    public required UartStopBitsChoice StopBits { get; init; }
    public required UartParityChoice Parity { get; init; }
    public required UartModeChoice Mode { get; init; }
    public required UartHwFlowCtlChoice HwFlowCtl { get; init; }
    public required UartOverSamplingChoice OverSampling { get; init; }
    public required UartOneBitSamplingChoice OneBitSampling { get; init; }
    public required UartClockPrescalerChoice ClockPrescaler { get; init; }
}
public sealed class UartWordLengthChoice
{
    private UartWordLengthChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static UartWordLengthChoice UART_WORDLENGTH_7B { get; } = new("UART_WORDLENGTH_7B", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart_ex.h", 71);
    public static UartWordLengthChoice UART_WORDLENGTH_8B { get; } = new("UART_WORDLENGTH_8B", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart_ex.h", 72);
    public static UartWordLengthChoice UART_WORDLENGTH_9B { get; } = new("UART_WORDLENGTH_9B", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart_ex.h", 73);
}
public sealed class UartStopBitsChoice
{
    private UartStopBitsChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static UartStopBitsChoice UART_STOPBITS_0_5 { get; } = new("UART_STOPBITS_0_5", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 380);
    public static UartStopBitsChoice UART_STOPBITS_1 { get; } = new("UART_STOPBITS_1", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 381);
    public static UartStopBitsChoice UART_STOPBITS_1_5 { get; } = new("UART_STOPBITS_1_5", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 382);
    public static UartStopBitsChoice UART_STOPBITS_2 { get; } = new("UART_STOPBITS_2", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 383);
}
public sealed class UartParityChoice
{
    private UartParityChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static UartParityChoice UART_PARITY_NONE { get; } = new("UART_PARITY_NONE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 391);
    public static UartParityChoice UART_PARITY_EVEN { get; } = new("UART_PARITY_EVEN", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 392);
    public static UartParityChoice UART_PARITY_ODD { get; } = new("UART_PARITY_ODD", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 393);
}
public sealed class UartModeChoice
{
    private UartModeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static UartModeChoice UART_MODE_RX { get; } = new("UART_MODE_RX", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 412);
    public static UartModeChoice UART_MODE_TX { get; } = new("UART_MODE_TX", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 413);
    public static UartModeChoice UART_MODE_TX_RX { get; } = new("UART_MODE_TX_RX", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 414);
}
public sealed class UartHwFlowCtlChoice
{
    private UartHwFlowCtlChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static UartHwFlowCtlChoice UART_HWCONTROL_NONE { get; } = new("UART_HWCONTROL_NONE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 401);
    public static UartHwFlowCtlChoice UART_HWCONTROL_RTS { get; } = new("UART_HWCONTROL_RTS", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 402);
    public static UartHwFlowCtlChoice UART_HWCONTROL_CTS { get; } = new("UART_HWCONTROL_CTS", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 403);
    public static UartHwFlowCtlChoice UART_HWCONTROL_RTS_CTS { get; } = new("UART_HWCONTROL_RTS_CTS", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 404);
}
public sealed class UartOverSamplingChoice
{
    private UartOverSamplingChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static UartOverSamplingChoice UART_OVERSAMPLING_16 { get; } = new("UART_OVERSAMPLING_16", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 431);
    public static UartOverSamplingChoice UART_OVERSAMPLING_8 { get; } = new("UART_OVERSAMPLING_8", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 432);
}
public sealed class UartOneBitSamplingChoice
{
    private UartOneBitSamplingChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static UartOneBitSamplingChoice UART_ONE_BIT_SAMPLE_DISABLE { get; } = new("UART_ONE_BIT_SAMPLE_DISABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 440);
    public static UartOneBitSamplingChoice UART_ONE_BIT_SAMPLE_ENABLE { get; } = new("UART_ONE_BIT_SAMPLE_ENABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 441);
}
public sealed class UartClockPrescalerChoice
{
    private UartClockPrescalerChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static UartClockPrescalerChoice UART_PRESCALER_DIV1 { get; } = new("UART_PRESCALER_DIV1", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 449);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV2 { get; } = new("UART_PRESCALER_DIV2", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 450);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV4 { get; } = new("UART_PRESCALER_DIV4", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 451);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV6 { get; } = new("UART_PRESCALER_DIV6", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 452);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV8 { get; } = new("UART_PRESCALER_DIV8", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 453);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV10 { get; } = new("UART_PRESCALER_DIV10", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 454);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV12 { get; } = new("UART_PRESCALER_DIV12", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 455);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV16 { get; } = new("UART_PRESCALER_DIV16", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 456);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV32 { get; } = new("UART_PRESCALER_DIV32", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 457);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV64 { get; } = new("UART_PRESCALER_DIV64", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 458);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV128 { get; } = new("UART_PRESCALER_DIV128", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 459);
    public static UartClockPrescalerChoice UART_PRESCALER_DIV256 { get; } = new("UART_PRESCALER_DIV256", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 460);
}
public sealed class SpiInit
{
    public required SpiModeChoice Mode { get; init; }
    public required SpiDirectionChoice Direction { get; init; }
    public required SpiDataSizeChoice DataSize { get; init; }
    public required SpiCLKPolarityChoice CLKPolarity { get; init; }
    public required SpiCLKPhaseChoice CLKPhase { get; init; }
    public required SpiNSSChoice NSS { get; init; }
    public required SpiBaudRatePrescalerChoice BaudRatePrescaler { get; init; }
    public required SpiFirstBitChoice FirstBit { get; init; }
    public required SpiTIModeChoice TIMode { get; init; }
    public required SpiCRCCalculationChoice CRCCalculation { get; init; }
    public required uint CRCPolynomial { get; init; }
    public required SpiCRCLengthChoice CRCLength { get; init; }
    public required SpiNSSPModeChoice NSSPMode { get; init; }
    public required SpiNSSPolarityChoice NSSPolarity { get; init; }
    public required SpiFifoThresholdChoice FifoThreshold { get; init; }
    public required SpiTxCRCInitializationPatternChoice TxCRCInitializationPattern { get; init; }
    public required SpiRxCRCInitializationPatternChoice RxCRCInitializationPattern { get; init; }
    public required SpiMasterSSIdlenessChoice MasterSSIdleness { get; init; }
    public required SpiMasterInterDataIdlenessChoice MasterInterDataIdleness { get; init; }
    public required SpiMasterReceiverAutoSuspChoice MasterReceiverAutoSusp { get; init; }
    public required SpiMasterKeepIOStateChoice MasterKeepIOState { get; init; }
    public required SpiIOSwapChoice IOSwap { get; init; }
}
public sealed class SpiModeChoice
{
    private SpiModeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiModeChoice SPI_MODE_SLAVE { get; } = new("SPI_MODE_SLAVE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 296);
    public static SpiModeChoice SPI_MODE_MASTER { get; } = new("SPI_MODE_MASTER", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 297);
}
public sealed class SpiDirectionChoice
{
    private SpiDirectionChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiDirectionChoice SPI_DIRECTION_2LINES { get; } = new("SPI_DIRECTION_2LINES", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 305);
    public static SpiDirectionChoice SPI_DIRECTION_2LINES_TXONLY { get; } = new("SPI_DIRECTION_2LINES_TXONLY", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 306);
    public static SpiDirectionChoice SPI_DIRECTION_2LINES_RXONLY { get; } = new("SPI_DIRECTION_2LINES_RXONLY", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 307);
    public static SpiDirectionChoice SPI_DIRECTION_1LINE { get; } = new("SPI_DIRECTION_1LINE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 308);
}
public sealed class SpiDataSizeChoice
{
    private SpiDataSizeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiDataSizeChoice SPI_DATASIZE_4BIT { get; } = new("SPI_DATASIZE_4BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 316);
    public static SpiDataSizeChoice SPI_DATASIZE_5BIT { get; } = new("SPI_DATASIZE_5BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 317);
    public static SpiDataSizeChoice SPI_DATASIZE_6BIT { get; } = new("SPI_DATASIZE_6BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 318);
    public static SpiDataSizeChoice SPI_DATASIZE_7BIT { get; } = new("SPI_DATASIZE_7BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 319);
    public static SpiDataSizeChoice SPI_DATASIZE_8BIT { get; } = new("SPI_DATASIZE_8BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 320);
    public static SpiDataSizeChoice SPI_DATASIZE_9BIT { get; } = new("SPI_DATASIZE_9BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 321);
    public static SpiDataSizeChoice SPI_DATASIZE_10BIT { get; } = new("SPI_DATASIZE_10BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 322);
    public static SpiDataSizeChoice SPI_DATASIZE_11BIT { get; } = new("SPI_DATASIZE_11BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 323);
    public static SpiDataSizeChoice SPI_DATASIZE_12BIT { get; } = new("SPI_DATASIZE_12BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 324);
    public static SpiDataSizeChoice SPI_DATASIZE_13BIT { get; } = new("SPI_DATASIZE_13BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 325);
    public static SpiDataSizeChoice SPI_DATASIZE_14BIT { get; } = new("SPI_DATASIZE_14BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 326);
    public static SpiDataSizeChoice SPI_DATASIZE_15BIT { get; } = new("SPI_DATASIZE_15BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 327);
    public static SpiDataSizeChoice SPI_DATASIZE_16BIT { get; } = new("SPI_DATASIZE_16BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 328);
    public static SpiDataSizeChoice SPI_DATASIZE_17BIT { get; } = new("SPI_DATASIZE_17BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 329);
    public static SpiDataSizeChoice SPI_DATASIZE_18BIT { get; } = new("SPI_DATASIZE_18BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 330);
    public static SpiDataSizeChoice SPI_DATASIZE_19BIT { get; } = new("SPI_DATASIZE_19BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 331);
    public static SpiDataSizeChoice SPI_DATASIZE_20BIT { get; } = new("SPI_DATASIZE_20BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 332);
    public static SpiDataSizeChoice SPI_DATASIZE_21BIT { get; } = new("SPI_DATASIZE_21BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 333);
    public static SpiDataSizeChoice SPI_DATASIZE_22BIT { get; } = new("SPI_DATASIZE_22BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 334);
    public static SpiDataSizeChoice SPI_DATASIZE_23BIT { get; } = new("SPI_DATASIZE_23BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 335);
    public static SpiDataSizeChoice SPI_DATASIZE_24BIT { get; } = new("SPI_DATASIZE_24BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 336);
    public static SpiDataSizeChoice SPI_DATASIZE_25BIT { get; } = new("SPI_DATASIZE_25BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 337);
    public static SpiDataSizeChoice SPI_DATASIZE_26BIT { get; } = new("SPI_DATASIZE_26BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 338);
    public static SpiDataSizeChoice SPI_DATASIZE_27BIT { get; } = new("SPI_DATASIZE_27BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 339);
    public static SpiDataSizeChoice SPI_DATASIZE_28BIT { get; } = new("SPI_DATASIZE_28BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 340);
    public static SpiDataSizeChoice SPI_DATASIZE_29BIT { get; } = new("SPI_DATASIZE_29BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 341);
    public static SpiDataSizeChoice SPI_DATASIZE_30BIT { get; } = new("SPI_DATASIZE_30BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 342);
    public static SpiDataSizeChoice SPI_DATASIZE_31BIT { get; } = new("SPI_DATASIZE_31BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 343);
    public static SpiDataSizeChoice SPI_DATASIZE_32BIT { get; } = new("SPI_DATASIZE_32BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 344);
}
public sealed class SpiCLKPolarityChoice
{
    private SpiCLKPolarityChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiCLKPolarityChoice SPI_POLARITY_LOW { get; } = new("SPI_POLARITY_LOW", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 352);
    public static SpiCLKPolarityChoice SPI_POLARITY_HIGH { get; } = new("SPI_POLARITY_HIGH", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 353);
}
public sealed class SpiCLKPhaseChoice
{
    private SpiCLKPhaseChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiCLKPhaseChoice SPI_PHASE_1EDGE { get; } = new("SPI_PHASE_1EDGE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 361);
    public static SpiCLKPhaseChoice SPI_PHASE_2EDGE { get; } = new("SPI_PHASE_2EDGE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 362);
}
public sealed class SpiNSSChoice
{
    private SpiNSSChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiNSSChoice SPI_NSS_SOFT { get; } = new("SPI_NSS_SOFT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 370);
    public static SpiNSSChoice SPI_NSS_HARD_INPUT { get; } = new("SPI_NSS_HARD_INPUT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 371);
    public static SpiNSSChoice SPI_NSS_HARD_OUTPUT { get; } = new("SPI_NSS_HARD_OUTPUT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 372);
}
public sealed class SpiBaudRatePrescalerChoice
{
    private SpiBaudRatePrescalerChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiBaudRatePrescalerChoice SPI_BAUDRATEPRESCALER_2 { get; } = new("SPI_BAUDRATEPRESCALER_2", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 389);
    public static SpiBaudRatePrescalerChoice SPI_BAUDRATEPRESCALER_4 { get; } = new("SPI_BAUDRATEPRESCALER_4", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 390);
    public static SpiBaudRatePrescalerChoice SPI_BAUDRATEPRESCALER_8 { get; } = new("SPI_BAUDRATEPRESCALER_8", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 391);
    public static SpiBaudRatePrescalerChoice SPI_BAUDRATEPRESCALER_16 { get; } = new("SPI_BAUDRATEPRESCALER_16", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 392);
    public static SpiBaudRatePrescalerChoice SPI_BAUDRATEPRESCALER_32 { get; } = new("SPI_BAUDRATEPRESCALER_32", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 393);
    public static SpiBaudRatePrescalerChoice SPI_BAUDRATEPRESCALER_64 { get; } = new("SPI_BAUDRATEPRESCALER_64", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 394);
    public static SpiBaudRatePrescalerChoice SPI_BAUDRATEPRESCALER_128 { get; } = new("SPI_BAUDRATEPRESCALER_128", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 395);
    public static SpiBaudRatePrescalerChoice SPI_BAUDRATEPRESCALER_256 { get; } = new("SPI_BAUDRATEPRESCALER_256", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 396);
}
public sealed class SpiFirstBitChoice
{
    private SpiFirstBitChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiFirstBitChoice SPI_FIRSTBIT_MSB { get; } = new("SPI_FIRSTBIT_MSB", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 404);
    public static SpiFirstBitChoice SPI_FIRSTBIT_LSB { get; } = new("SPI_FIRSTBIT_LSB", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 405);
}
public sealed class SpiTIModeChoice
{
    private SpiTIModeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiTIModeChoice SPI_TIMODE_DISABLE { get; } = new("SPI_TIMODE_DISABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 413);
    public static SpiTIModeChoice SPI_TIMODE_ENABLE { get; } = new("SPI_TIMODE_ENABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 414);
}
public sealed class SpiCRCCalculationChoice
{
    private SpiCRCCalculationChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiCRCCalculationChoice SPI_CRCCALCULATION_DISABLE { get; } = new("SPI_CRCCALCULATION_DISABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 422);
    public static SpiCRCCalculationChoice SPI_CRCCALCULATION_ENABLE { get; } = new("SPI_CRCCALCULATION_ENABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 423);
}
public sealed class SpiCRCLengthChoice
{
    private SpiCRCLengthChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_DATASIZE { get; } = new("SPI_CRC_LENGTH_DATASIZE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 431);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_4BIT { get; } = new("SPI_CRC_LENGTH_4BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 432);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_5BIT { get; } = new("SPI_CRC_LENGTH_5BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 433);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_6BIT { get; } = new("SPI_CRC_LENGTH_6BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 434);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_7BIT { get; } = new("SPI_CRC_LENGTH_7BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 435);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_8BIT { get; } = new("SPI_CRC_LENGTH_8BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 436);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_9BIT { get; } = new("SPI_CRC_LENGTH_9BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 437);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_10BIT { get; } = new("SPI_CRC_LENGTH_10BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 438);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_11BIT { get; } = new("SPI_CRC_LENGTH_11BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 439);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_12BIT { get; } = new("SPI_CRC_LENGTH_12BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 440);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_13BIT { get; } = new("SPI_CRC_LENGTH_13BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 441);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_14BIT { get; } = new("SPI_CRC_LENGTH_14BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 442);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_15BIT { get; } = new("SPI_CRC_LENGTH_15BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 443);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_16BIT { get; } = new("SPI_CRC_LENGTH_16BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 444);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_17BIT { get; } = new("SPI_CRC_LENGTH_17BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 445);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_18BIT { get; } = new("SPI_CRC_LENGTH_18BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 446);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_19BIT { get; } = new("SPI_CRC_LENGTH_19BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 447);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_20BIT { get; } = new("SPI_CRC_LENGTH_20BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 448);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_21BIT { get; } = new("SPI_CRC_LENGTH_21BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 449);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_22BIT { get; } = new("SPI_CRC_LENGTH_22BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 450);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_23BIT { get; } = new("SPI_CRC_LENGTH_23BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 451);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_24BIT { get; } = new("SPI_CRC_LENGTH_24BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 452);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_25BIT { get; } = new("SPI_CRC_LENGTH_25BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 453);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_26BIT { get; } = new("SPI_CRC_LENGTH_26BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 454);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_27BIT { get; } = new("SPI_CRC_LENGTH_27BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 455);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_28BIT { get; } = new("SPI_CRC_LENGTH_28BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 456);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_29BIT { get; } = new("SPI_CRC_LENGTH_29BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 457);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_30BIT { get; } = new("SPI_CRC_LENGTH_30BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 458);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_31BIT { get; } = new("SPI_CRC_LENGTH_31BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 459);
    public static SpiCRCLengthChoice SPI_CRC_LENGTH_32BIT { get; } = new("SPI_CRC_LENGTH_32BIT", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 460);
}
public sealed class SpiNSSPModeChoice
{
    private SpiNSSPModeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiNSSPModeChoice SPI_NSS_PULSE_DISABLE { get; } = new("SPI_NSS_PULSE_DISABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 380);
    public static SpiNSSPModeChoice SPI_NSS_PULSE_ENABLE { get; } = new("SPI_NSS_PULSE_ENABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 381);
}
public sealed class SpiNSSPolarityChoice
{
    private SpiNSSPolarityChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiNSSPolarityChoice SPI_NSS_POLARITY_LOW { get; } = new("SPI_NSS_POLARITY_LOW", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 500);
    public static SpiNSSPolarityChoice SPI_NSS_POLARITY_HIGH { get; } = new("SPI_NSS_POLARITY_HIGH", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 501);
}
public sealed class SpiFifoThresholdChoice
{
    private SpiFifoThresholdChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_01DATA { get; } = new("SPI_FIFO_THRESHOLD_01DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 468);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_02DATA { get; } = new("SPI_FIFO_THRESHOLD_02DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 469);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_03DATA { get; } = new("SPI_FIFO_THRESHOLD_03DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 470);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_04DATA { get; } = new("SPI_FIFO_THRESHOLD_04DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 471);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_05DATA { get; } = new("SPI_FIFO_THRESHOLD_05DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 472);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_06DATA { get; } = new("SPI_FIFO_THRESHOLD_06DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 473);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_07DATA { get; } = new("SPI_FIFO_THRESHOLD_07DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 474);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_08DATA { get; } = new("SPI_FIFO_THRESHOLD_08DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 475);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_09DATA { get; } = new("SPI_FIFO_THRESHOLD_09DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 476);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_10DATA { get; } = new("SPI_FIFO_THRESHOLD_10DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 477);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_11DATA { get; } = new("SPI_FIFO_THRESHOLD_11DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 478);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_12DATA { get; } = new("SPI_FIFO_THRESHOLD_12DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 479);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_13DATA { get; } = new("SPI_FIFO_THRESHOLD_13DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 480);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_14DATA { get; } = new("SPI_FIFO_THRESHOLD_14DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 481);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_15DATA { get; } = new("SPI_FIFO_THRESHOLD_15DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 482);
    public static SpiFifoThresholdChoice SPI_FIFO_THRESHOLD_16DATA { get; } = new("SPI_FIFO_THRESHOLD_16DATA", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 483);
}
public sealed class SpiTxCRCInitializationPatternChoice
{
    private SpiTxCRCInitializationPatternChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiTxCRCInitializationPatternChoice SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN { get; } = new("SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 491);
    public static SpiTxCRCInitializationPatternChoice SPI_CRC_INITIALIZATION_ALL_ONE_PATTERN { get; } = new("SPI_CRC_INITIALIZATION_ALL_ONE_PATTERN", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 492);
}
public sealed class SpiRxCRCInitializationPatternChoice
{
    private SpiRxCRCInitializationPatternChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiRxCRCInitializationPatternChoice SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN { get; } = new("SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 491);
    public static SpiRxCRCInitializationPatternChoice SPI_CRC_INITIALIZATION_ALL_ONE_PATTERN { get; } = new("SPI_CRC_INITIALIZATION_ALL_ONE_PATTERN", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 492);
}
public sealed class SpiMasterSSIdlenessChoice
{
    private SpiMasterSSIdlenessChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_00CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_00CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 527);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_01CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_01CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 528);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_02CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_02CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 529);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_03CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_03CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 530);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_04CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_04CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 531);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_05CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_05CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 532);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_06CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_06CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 533);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_07CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_07CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 534);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_08CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_08CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 535);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_09CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_09CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 536);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_10CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_10CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 537);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_11CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_11CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 538);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_12CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_12CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 539);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_13CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_13CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 540);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_14CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_14CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 541);
    public static SpiMasterSSIdlenessChoice SPI_MASTER_SS_IDLENESS_15CYCLE { get; } = new("SPI_MASTER_SS_IDLENESS_15CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 542);
}
public sealed class SpiMasterInterDataIdlenessChoice
{
    private SpiMasterInterDataIdlenessChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_00CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_00CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 550);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_01CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_01CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 551);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_02CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_02CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 552);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_03CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_03CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 553);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_04CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_04CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 554);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_05CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_05CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 555);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_06CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_06CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 556);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_07CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_07CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 557);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_08CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_08CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 558);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_09CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_09CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 559);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_10CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_10CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 560);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_11CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_11CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 561);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_12CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_12CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 562);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_13CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_13CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 563);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_14CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_14CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 564);
    public static SpiMasterInterDataIdlenessChoice SPI_MASTER_INTERDATA_IDLENESS_15CYCLE { get; } = new("SPI_MASTER_INTERDATA_IDLENESS_15CYCLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 565);
}
public sealed class SpiMasterReceiverAutoSuspChoice
{
    private SpiMasterReceiverAutoSuspChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiMasterReceiverAutoSuspChoice SPI_MASTER_RX_AUTOSUSP_DISABLE { get; } = new("SPI_MASTER_RX_AUTOSUSP_DISABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 573);
    public static SpiMasterReceiverAutoSuspChoice SPI_MASTER_RX_AUTOSUSP_ENABLE { get; } = new("SPI_MASTER_RX_AUTOSUSP_ENABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 574);
}
public sealed class SpiMasterKeepIOStateChoice
{
    private SpiMasterKeepIOStateChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiMasterKeepIOStateChoice SPI_MASTER_KEEP_IO_STATE_DISABLE { get; } = new("SPI_MASTER_KEEP_IO_STATE_DISABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 509);
    public static SpiMasterKeepIOStateChoice SPI_MASTER_KEEP_IO_STATE_ENABLE { get; } = new("SPI_MASTER_KEEP_IO_STATE_ENABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 510);
}
public sealed class SpiIOSwapChoice
{
    private SpiIOSwapChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static SpiIOSwapChoice SPI_IO_SWAP_DISABLE { get; } = new("SPI_IO_SWAP_DISABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 518);
    public static SpiIOSwapChoice SPI_IO_SWAP_ENABLE { get; } = new("SPI_IO_SWAP_ENABLE", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 519);
}
public sealed class FdcanInit
{
    public required FdcanFrameFormatChoice FrameFormat { get; init; }
    public required FdcanModeChoice Mode { get; init; }
    public required FdcanAutoRetransmissionChoice AutoRetransmission { get; init; }
    public required FdcanTransmitPauseChoice TransmitPause { get; init; }
    public required FdcanProtocolExceptionChoice ProtocolException { get; init; }
    public required uint NominalPrescaler { get; init; }
    public required uint NominalSyncJumpWidth { get; init; }
    public required uint NominalTimeSeg1 { get; init; }
    public required uint NominalTimeSeg2 { get; init; }
    public required uint DataPrescaler { get; init; }
    public required uint DataSyncJumpWidth { get; init; }
    public required uint DataTimeSeg1 { get; init; }
    public required uint DataTimeSeg2 { get; init; }
    public required uint MessageRAMOffset { get; init; }
    public required uint StdFiltersNbr { get; init; }
    public required uint ExtFiltersNbr { get; init; }
    public required uint RxFifo0ElmtsNbr { get; init; }
    public required FdcanRxFifo0ElmtSizeChoice RxFifo0ElmtSize { get; init; }
    public required uint RxFifo1ElmtsNbr { get; init; }
    public required FdcanRxFifo1ElmtSizeChoice RxFifo1ElmtSize { get; init; }
    public required uint RxBuffersNbr { get; init; }
    public required FdcanRxBufferSizeChoice RxBufferSize { get; init; }
    public required uint TxEventsNbr { get; init; }
    public required uint TxBuffersNbr { get; init; }
    public required uint TxFifoQueueElmtsNbr { get; init; }
    public required FdcanTxFifoQueueModeChoice TxFifoQueueMode { get; init; }
    public required FdcanTxElmtSizeChoice TxElmtSize { get; init; }
}
public sealed class FdcanFrameFormatChoice
{
    private FdcanFrameFormatChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanFrameFormatChoice FDCAN_FRAME_CLASSIC { get; } = new("FDCAN_FRAME_CLASSIC", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 845);
    public static FdcanFrameFormatChoice FDCAN_FRAME_FD_NO_BRS { get; } = new("FDCAN_FRAME_FD_NO_BRS", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 846);
    public static FdcanFrameFormatChoice FDCAN_FRAME_FD_BRS { get; } = new("FDCAN_FRAME_FD_BRS", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 847);
}
public sealed class FdcanModeChoice
{
    private FdcanModeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanModeChoice FDCAN_MODE_NORMAL { get; } = new("FDCAN_MODE_NORMAL", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 855);
    public static FdcanModeChoice FDCAN_MODE_RESTRICTED_OPERATION { get; } = new("FDCAN_MODE_RESTRICTED_OPERATION", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 856);
    public static FdcanModeChoice FDCAN_MODE_BUS_MONITORING { get; } = new("FDCAN_MODE_BUS_MONITORING", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 857);
    public static FdcanModeChoice FDCAN_MODE_INTERNAL_LOOPBACK { get; } = new("FDCAN_MODE_INTERNAL_LOOPBACK", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 858);
    public static FdcanModeChoice FDCAN_MODE_EXTERNAL_LOOPBACK { get; } = new("FDCAN_MODE_EXTERNAL_LOOPBACK", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 859);
}
public sealed class FdcanAutoRetransmissionChoice
{
    private FdcanAutoRetransmissionChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanAutoRetransmissionChoice DISABLE { get; } = new("DISABLE", "hal/CMSIS/Device/ST/STM32H7xx/Include/stm32h7xx.h", 188);
    public static FdcanAutoRetransmissionChoice ENABLE { get; } = new("ENABLE", "hal/CMSIS/Device/ST/STM32H7xx/Include/stm32h7xx.h", 189);
}
public sealed class FdcanTransmitPauseChoice
{
    private FdcanTransmitPauseChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanTransmitPauseChoice DISABLE { get; } = new("DISABLE", "hal/CMSIS/Device/ST/STM32H7xx/Include/stm32h7xx.h", 188);
    public static FdcanTransmitPauseChoice ENABLE { get; } = new("ENABLE", "hal/CMSIS/Device/ST/STM32H7xx/Include/stm32h7xx.h", 189);
}
public sealed class FdcanProtocolExceptionChoice
{
    private FdcanProtocolExceptionChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanProtocolExceptionChoice DISABLE { get; } = new("DISABLE", "hal/CMSIS/Device/ST/STM32H7xx/Include/stm32h7xx.h", 188);
    public static FdcanProtocolExceptionChoice ENABLE { get; } = new("ENABLE", "hal/CMSIS/Device/ST/STM32H7xx/Include/stm32h7xx.h", 189);
}
public sealed class FdcanRxFifo0ElmtSizeChoice
{
    private FdcanRxFifo0ElmtSizeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanRxFifo0ElmtSizeChoice FDCAN_DATA_BYTES_8 { get; } = new("FDCAN_DATA_BYTES_8", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 928);
    public static FdcanRxFifo0ElmtSizeChoice FDCAN_DATA_BYTES_12 { get; } = new("FDCAN_DATA_BYTES_12", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 929);
    public static FdcanRxFifo0ElmtSizeChoice FDCAN_DATA_BYTES_16 { get; } = new("FDCAN_DATA_BYTES_16", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 930);
    public static FdcanRxFifo0ElmtSizeChoice FDCAN_DATA_BYTES_20 { get; } = new("FDCAN_DATA_BYTES_20", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 931);
    public static FdcanRxFifo0ElmtSizeChoice FDCAN_DATA_BYTES_24 { get; } = new("FDCAN_DATA_BYTES_24", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 932);
    public static FdcanRxFifo0ElmtSizeChoice FDCAN_DATA_BYTES_32 { get; } = new("FDCAN_DATA_BYTES_32", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 933);
    public static FdcanRxFifo0ElmtSizeChoice FDCAN_DATA_BYTES_48 { get; } = new("FDCAN_DATA_BYTES_48", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 934);
    public static FdcanRxFifo0ElmtSizeChoice FDCAN_DATA_BYTES_64 { get; } = new("FDCAN_DATA_BYTES_64", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 935);
}
public sealed class FdcanRxFifo1ElmtSizeChoice
{
    private FdcanRxFifo1ElmtSizeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanRxFifo1ElmtSizeChoice FDCAN_DATA_BYTES_8 { get; } = new("FDCAN_DATA_BYTES_8", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 928);
    public static FdcanRxFifo1ElmtSizeChoice FDCAN_DATA_BYTES_12 { get; } = new("FDCAN_DATA_BYTES_12", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 929);
    public static FdcanRxFifo1ElmtSizeChoice FDCAN_DATA_BYTES_16 { get; } = new("FDCAN_DATA_BYTES_16", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 930);
    public static FdcanRxFifo1ElmtSizeChoice FDCAN_DATA_BYTES_20 { get; } = new("FDCAN_DATA_BYTES_20", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 931);
    public static FdcanRxFifo1ElmtSizeChoice FDCAN_DATA_BYTES_24 { get; } = new("FDCAN_DATA_BYTES_24", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 932);
    public static FdcanRxFifo1ElmtSizeChoice FDCAN_DATA_BYTES_32 { get; } = new("FDCAN_DATA_BYTES_32", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 933);
    public static FdcanRxFifo1ElmtSizeChoice FDCAN_DATA_BYTES_48 { get; } = new("FDCAN_DATA_BYTES_48", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 934);
    public static FdcanRxFifo1ElmtSizeChoice FDCAN_DATA_BYTES_64 { get; } = new("FDCAN_DATA_BYTES_64", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 935);
}
public sealed class FdcanRxBufferSizeChoice
{
    private FdcanRxBufferSizeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanRxBufferSizeChoice FDCAN_DATA_BYTES_8 { get; } = new("FDCAN_DATA_BYTES_8", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 928);
    public static FdcanRxBufferSizeChoice FDCAN_DATA_BYTES_12 { get; } = new("FDCAN_DATA_BYTES_12", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 929);
    public static FdcanRxBufferSizeChoice FDCAN_DATA_BYTES_16 { get; } = new("FDCAN_DATA_BYTES_16", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 930);
    public static FdcanRxBufferSizeChoice FDCAN_DATA_BYTES_20 { get; } = new("FDCAN_DATA_BYTES_20", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 931);
    public static FdcanRxBufferSizeChoice FDCAN_DATA_BYTES_24 { get; } = new("FDCAN_DATA_BYTES_24", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 932);
    public static FdcanRxBufferSizeChoice FDCAN_DATA_BYTES_32 { get; } = new("FDCAN_DATA_BYTES_32", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 933);
    public static FdcanRxBufferSizeChoice FDCAN_DATA_BYTES_48 { get; } = new("FDCAN_DATA_BYTES_48", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 934);
    public static FdcanRxBufferSizeChoice FDCAN_DATA_BYTES_64 { get; } = new("FDCAN_DATA_BYTES_64", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 935);
}
public sealed class FdcanTxFifoQueueModeChoice
{
    private FdcanTxFifoQueueModeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanTxFifoQueueModeChoice FDCAN_TX_FIFO_OPERATION { get; } = new("FDCAN_TX_FIFO_OPERATION", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 943);
    public static FdcanTxFifoQueueModeChoice FDCAN_TX_QUEUE_OPERATION { get; } = new("FDCAN_TX_QUEUE_OPERATION", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 944);
}
public sealed class FdcanTxElmtSizeChoice
{
    private FdcanTxElmtSizeChoice(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);
    internal string Macro { get; }
    internal string Source { get; }
    internal int Line { get; }
    public static FdcanTxElmtSizeChoice FDCAN_DATA_BYTES_8 { get; } = new("FDCAN_DATA_BYTES_8", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 928);
    public static FdcanTxElmtSizeChoice FDCAN_DATA_BYTES_12 { get; } = new("FDCAN_DATA_BYTES_12", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 929);
    public static FdcanTxElmtSizeChoice FDCAN_DATA_BYTES_16 { get; } = new("FDCAN_DATA_BYTES_16", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 930);
    public static FdcanTxElmtSizeChoice FDCAN_DATA_BYTES_20 { get; } = new("FDCAN_DATA_BYTES_20", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 931);
    public static FdcanTxElmtSizeChoice FDCAN_DATA_BYTES_24 { get; } = new("FDCAN_DATA_BYTES_24", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 932);
    public static FdcanTxElmtSizeChoice FDCAN_DATA_BYTES_32 { get; } = new("FDCAN_DATA_BYTES_32", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 933);
    public static FdcanTxElmtSizeChoice FDCAN_DATA_BYTES_48 { get; } = new("FDCAN_DATA_BYTES_48", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 934);
    public static FdcanTxElmtSizeChoice FDCAN_DATA_BYTES_64 { get; } = new("FDCAN_DATA_BYTES_64", "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 935);
}
internal static class HalFieldProjector
{
    internal static HalFieldValue[] Uart(UartInit value)
    {
        ArgumentNullException.ThrowIfNull(value);
        if (value.BaudRate < 1u || value.BaudRate > 4294967295u) throw new InvalidDataException("OSCFG_RANGE: Uart.BaudRate");
        ArgumentNullException.ThrowIfNull(value.WordLength);
        ArgumentNullException.ThrowIfNull(value.StopBits);
        ArgumentNullException.ThrowIfNull(value.Parity);
        ArgumentNullException.ThrowIfNull(value.Mode);
        ArgumentNullException.ThrowIfNull(value.HwFlowCtl);
        ArgumentNullException.ThrowIfNull(value.OverSampling);
        ArgumentNullException.ThrowIfNull(value.OneBitSampling);
        ArgumentNullException.ThrowIfNull(value.ClockPrescaler);
        return
        [
            new("BaudRate", value.BaudRate.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 48),
            new("WordLength", value.WordLength.Macro, value.WordLength.Source, value.WordLength.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 66),
            new("StopBits", value.StopBits.Macro, value.StopBits.Source, value.StopBits.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 69),
            new("Parity", value.Parity.Macro, value.Parity.Source, value.Parity.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 72),
            new("Mode", value.Mode.Macro, value.Mode.Source, value.Mode.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 79),
            new("HwFlowCtl", value.HwFlowCtl.Macro, value.HwFlowCtl.Source, value.HwFlowCtl.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 82),
            new("OverSampling", value.OverSampling.Macro, value.OverSampling.Source, value.OverSampling.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 86),
            new("OneBitSampling", value.OneBitSampling.Macro, value.OneBitSampling.Source, value.OneBitSampling.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 90),
            new("ClockPrescaler", value.ClockPrescaler.Macro, value.ClockPrescaler.Source, value.ClockPrescaler.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_uart.h", 94)
        ];
    }
    internal static HalFieldValue[] Spi(SpiInit value)
    {
        ArgumentNullException.ThrowIfNull(value);
        ArgumentNullException.ThrowIfNull(value.Mode);
        ArgumentNullException.ThrowIfNull(value.Direction);
        ArgumentNullException.ThrowIfNull(value.DataSize);
        ArgumentNullException.ThrowIfNull(value.CLKPolarity);
        ArgumentNullException.ThrowIfNull(value.CLKPhase);
        ArgumentNullException.ThrowIfNull(value.NSS);
        ArgumentNullException.ThrowIfNull(value.BaudRatePrescaler);
        ArgumentNullException.ThrowIfNull(value.FirstBit);
        ArgumentNullException.ThrowIfNull(value.TIMode);
        ArgumentNullException.ThrowIfNull(value.CRCCalculation);
        if (value.CRCPolynomial < 1u || value.CRCPolynomial > 65535u || (value.CRCPolynomial & 1u) == 0u) throw new InvalidDataException("OSCFG_RANGE: Spi.CRCPolynomial");
        ArgumentNullException.ThrowIfNull(value.CRCLength);
        ArgumentNullException.ThrowIfNull(value.NSSPMode);
        ArgumentNullException.ThrowIfNull(value.NSSPolarity);
        ArgumentNullException.ThrowIfNull(value.FifoThreshold);
        ArgumentNullException.ThrowIfNull(value.TxCRCInitializationPattern);
        ArgumentNullException.ThrowIfNull(value.RxCRCInitializationPattern);
        ArgumentNullException.ThrowIfNull(value.MasterSSIdleness);
        ArgumentNullException.ThrowIfNull(value.MasterInterDataIdleness);
        ArgumentNullException.ThrowIfNull(value.MasterReceiverAutoSusp);
        ArgumentNullException.ThrowIfNull(value.MasterKeepIOState);
        ArgumentNullException.ThrowIfNull(value.IOSwap);
        return
        [
            new("Mode", value.Mode.Macro, value.Mode.Source, value.Mode.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 48),
            new("Direction", value.Direction.Macro, value.Direction.Source, value.Direction.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 51),
            new("DataSize", value.DataSize.Macro, value.DataSize.Source, value.DataSize.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 54),
            new("CLKPolarity", value.CLKPolarity.Macro, value.CLKPolarity.Source, value.CLKPolarity.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 57),
            new("CLKPhase", value.CLKPhase.Macro, value.CLKPhase.Source, value.CLKPhase.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 60),
            new("NSS", value.NSS.Macro, value.NSS.Source, value.NSS.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 63),
            new("BaudRatePrescaler", value.BaudRatePrescaler.Macro, value.BaudRatePrescaler.Source, value.BaudRatePrescaler.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 68),
            new("FirstBit", value.FirstBit.Macro, value.FirstBit.Source, value.FirstBit.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 74),
            new("TIMode", value.TIMode.Macro, value.TIMode.Source, value.TIMode.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 77),
            new("CRCCalculation", value.CRCCalculation.Macro, value.CRCCalculation.Source, value.CRCCalculation.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 80),
            new("CRCPolynomial", value.CRCPolynomial.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 83),
            new("CRCLength", value.CRCLength.Macro, value.CRCLength.Source, value.CRCLength.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 87),
            new("NSSPMode", value.NSSPMode.Macro, value.NSSPMode.Source, value.NSSPMode.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 90),
            new("NSSPolarity", value.NSSPolarity.Macro, value.NSSPolarity.Source, value.NSSPolarity.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 96),
            new("FifoThreshold", value.FifoThreshold.Macro, value.FifoThreshold.Source, value.FifoThreshold.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 100),
            new("TxCRCInitializationPattern", value.TxCRCInitializationPattern.Macro, value.TxCRCInitializationPattern.Source, value.TxCRCInitializationPattern.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 103),
            new("RxCRCInitializationPattern", value.RxCRCInitializationPattern.Macro, value.RxCRCInitializationPattern.Source, value.RxCRCInitializationPattern.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 107),
            new("MasterSSIdleness", value.MasterSSIdleness.Macro, value.MasterSSIdleness.Source, value.MasterSSIdleness.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 111),
            new("MasterInterDataIdleness", value.MasterInterDataIdleness.Macro, value.MasterInterDataIdleness.Source, value.MasterInterDataIdleness.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 116),
            new("MasterReceiverAutoSusp", value.MasterReceiverAutoSusp.Macro, value.MasterReceiverAutoSusp.Source, value.MasterReceiverAutoSusp.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 121),
            new("MasterKeepIOState", value.MasterKeepIOState.Macro, value.MasterKeepIOState.Source, value.MasterKeepIOState.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 125),
            new("IOSwap", value.IOSwap.Macro, value.IOSwap.Source, value.IOSwap.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_spi.h", 128)
        ];
    }
    internal static HalFieldValue[] Fdcan(FdcanInit value)
    {
        ArgumentNullException.ThrowIfNull(value);
        ArgumentNullException.ThrowIfNull(value.FrameFormat);
        ArgumentNullException.ThrowIfNull(value.Mode);
        ArgumentNullException.ThrowIfNull(value.AutoRetransmission);
        ArgumentNullException.ThrowIfNull(value.TransmitPause);
        ArgumentNullException.ThrowIfNull(value.ProtocolException);
        if (value.NominalPrescaler < 1u || value.NominalPrescaler > 512u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.NominalPrescaler");
        if (value.NominalSyncJumpWidth < 1u || value.NominalSyncJumpWidth > 128u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.NominalSyncJumpWidth");
        if (value.NominalTimeSeg1 < 2u || value.NominalTimeSeg1 > 256u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.NominalTimeSeg1");
        if (value.NominalTimeSeg2 < 2u || value.NominalTimeSeg2 > 128u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.NominalTimeSeg2");
        if (value.DataPrescaler < 1u || value.DataPrescaler > 32u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.DataPrescaler");
        if (value.DataSyncJumpWidth < 1u || value.DataSyncJumpWidth > 16u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.DataSyncJumpWidth");
        if (value.DataTimeSeg1 < 1u || value.DataTimeSeg1 > 32u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.DataTimeSeg1");
        if (value.DataTimeSeg2 < 1u || value.DataTimeSeg2 > 16u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.DataTimeSeg2");
        if (value.MessageRAMOffset < 0u || value.MessageRAMOffset > 2560u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.MessageRAMOffset");
        if (value.StdFiltersNbr < 0u || value.StdFiltersNbr > 128u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.StdFiltersNbr");
        if (value.ExtFiltersNbr < 0u || value.ExtFiltersNbr > 64u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.ExtFiltersNbr");
        if (value.RxFifo0ElmtsNbr < 0u || value.RxFifo0ElmtsNbr > 64u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.RxFifo0ElmtsNbr");
        ArgumentNullException.ThrowIfNull(value.RxFifo0ElmtSize);
        if (value.RxFifo1ElmtsNbr < 0u || value.RxFifo1ElmtsNbr > 64u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.RxFifo1ElmtsNbr");
        ArgumentNullException.ThrowIfNull(value.RxFifo1ElmtSize);
        if (value.RxBuffersNbr < 0u || value.RxBuffersNbr > 64u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.RxBuffersNbr");
        ArgumentNullException.ThrowIfNull(value.RxBufferSize);
        if (value.TxEventsNbr < 0u || value.TxEventsNbr > 32u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.TxEventsNbr");
        if (value.TxBuffersNbr < 0u || value.TxBuffersNbr > 32u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.TxBuffersNbr");
        if (value.TxFifoQueueElmtsNbr < 0u || value.TxFifoQueueElmtsNbr > 32u) throw new InvalidDataException("OSCFG_RANGE: Fdcan.TxFifoQueueElmtsNbr");
        ArgumentNullException.ThrowIfNull(value.TxFifoQueueMode);
        ArgumentNullException.ThrowIfNull(value.TxElmtSize);
        return
        [
            new("FrameFormat", value.FrameFormat.Macro, value.FrameFormat.Source, value.FrameFormat.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 61),
            new("Mode", value.Mode.Macro, value.Mode.Source, value.Mode.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 64),
            new("AutoRetransmission", value.AutoRetransmission.Macro, value.AutoRetransmission.Source, value.AutoRetransmission.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 67),
            new("TransmitPause", value.TransmitPause.Macro, value.TransmitPause.Source, value.TransmitPause.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 70),
            new("ProtocolException", value.ProtocolException.Macro, value.ProtocolException.Source, value.ProtocolException.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 73),
            new("NominalPrescaler", value.NominalPrescaler.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 76),
            new("NominalSyncJumpWidth", value.NominalSyncJumpWidth.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 80),
            new("NominalTimeSeg1", value.NominalTimeSeg1.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 85),
            new("NominalTimeSeg2", value.NominalTimeSeg2.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 88),
            new("DataPrescaler", value.DataPrescaler.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 91),
            new("DataSyncJumpWidth", value.DataSyncJumpWidth.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 95),
            new("DataTimeSeg1", value.DataTimeSeg1.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 100),
            new("DataTimeSeg2", value.DataTimeSeg2.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 103),
            new("MessageRAMOffset", value.MessageRAMOffset.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 106),
            new("StdFiltersNbr", value.StdFiltersNbr.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 109),
            new("ExtFiltersNbr", value.ExtFiltersNbr.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 112),
            new("RxFifo0ElmtsNbr", value.RxFifo0ElmtsNbr.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 115),
            new("RxFifo0ElmtSize", value.RxFifo0ElmtSize.Macro, value.RxFifo0ElmtSize.Source, value.RxFifo0ElmtSize.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 118),
            new("RxFifo1ElmtsNbr", value.RxFifo1ElmtsNbr.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 121),
            new("RxFifo1ElmtSize", value.RxFifo1ElmtSize.Macro, value.RxFifo1ElmtSize.Source, value.RxFifo1ElmtSize.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 124),
            new("RxBuffersNbr", value.RxBuffersNbr.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 127),
            new("RxBufferSize", value.RxBufferSize.Macro, value.RxBufferSize.Source, value.RxBufferSize.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 130),
            new("TxEventsNbr", value.TxEventsNbr.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 133),
            new("TxBuffersNbr", value.TxBuffersNbr.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 136),
            new("TxFifoQueueElmtsNbr", value.TxFifoQueueElmtsNbr.ToString(System.Globalization.CultureInfo.InvariantCulture) + "U", null, 0, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 139),
            new("TxFifoQueueMode", value.TxFifoQueueMode.Macro, value.TxFifoQueueMode.Source, value.TxFifoQueueMode.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 142),
            new("TxElmtSize", value.TxElmtSize.Macro, value.TxElmtSize.Source, value.TxElmtSize.Line, "hal/STM32H7xx_HAL_Driver/Inc/stm32h7xx_hal_fdcan.h", 145)
        ];
    }
}
