using ST.STM32.STM32H7.Hal;

namespace ST.STM32.STM32H7;

public static class Stm32H7UartRoute
{
    // One 16-byte hardware FIFO, leaving half its depth for one tick of dispatch jitter.
    public static uint MaximumPolledRxTickUs(uint baud, uint frameHalfBits) =>
        checked((uint)(8UL * frameHalfBits * 500_000 / baud));

    public static uint UartAlternateFunction(this PartSelection chip, UartPeripheral peripheral, ChipPin tx, ChipPin rx)
    {
        if (peripheral.Part != chip || tx.Part != chip || rx.Part != chip)
            throw new InvalidDataException("OSCFG_REFERENCE: mixed chip instances in UART route.");
        _ = rx.AlternateFunction(peripheral.Name + "_RX");
        return tx.AlternateFunction(peripheral.Name + "_TX");
    }

    public static IReadOnlyDictionary<string, string> UartInitFields(UartInit init) =>
        HalFieldProjector.Uart(init).ToDictionary(f => f.Name, f => f.Value, StringComparer.Ordinal);

    public static (string Parity, uint StopHalfBits) ByteStreamFormat(IReadOnlyDictionary<string, string> line)
    {
        string parity = line["Parity"] switch
        {
            "UART_PARITY_NONE" => "none", "UART_PARITY_ODD" => "odd", "UART_PARITY_EVEN" => "even",
            _ => throw new InvalidDataException("OSCFG_REFERENCE: unsupported USART parity")
        };
        if (line["WordLength"] != (parity == "none" ? "UART_WORDLENGTH_8B" : "UART_WORDLENGTH_9B"))
            throw new InvalidDataException("OSCFG_REFERENCE: the byte-stream UART provider requires 8 payload bits");
        uint stop = line["StopBits"] switch
        {
            "UART_STOPBITS_1" => 2, "UART_STOPBITS_2" => 4,
            _ => throw new InvalidDataException("OSCFG_REFERENCE: USART requires one or two stop bits")
        };
        return (parity, stop);
    }

    public static void ValidateUart(this PartSelection chip, UartPeripheral peripheral, ChipPin tx, ChipPin rx, UartInit init)
    {
        ArgumentNullException.ThrowIfNull(peripheral);
        ArgumentNullException.ThrowIfNull(tx);
        ArgumentNullException.ThrowIfNull(rx);
        ArgumentNullException.ThrowIfNull(init);
        if (peripheral.Name == "LPUART1")
            throw new InvalidDataException("OSCFG_REFERENCE: LPUART1 uses a separate clock and BDMA binding.");
        if (peripheral.Part != chip ||
            !ReferenceEquals(init.Mode, UartModeChoice.UART_MODE_TX_RX) ||
            !ReferenceEquals(init.HwFlowCtl, UartHwFlowCtlChoice.UART_HWCONTROL_NONE))
            throw new InvalidDataException("OSCFG_REFERENCE: STM32H7 UART requires TX/RX without hardware flow control");
        if (tx.Part != chip || rx.Part != chip ||
            !tx.Signals.Contains(peripheral.Name + "_TX") ||
            !rx.Signals.Contains(peripheral.Name + "_RX"))
            throw new InvalidDataException("OSCFG_REFERENCE: UART pins do not belong to the selected part/instance route");
        if (init.OverSampling != UartOverSamplingChoice.UART_OVERSAMPLING_16 ||
            !ReferenceEquals(init.ClockPrescaler, UartClockPrescalerChoice.UART_PRESCALER_DIV1))
            throw new InvalidDataException("OSCFG_CLOCK: current USART provider requires oversampling 16 and prescaler 1");
        _ = UartInitFields(init);
    }
}
