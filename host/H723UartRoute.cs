using ST.STM32.STM32H7.Hal;

namespace ST.STM32.STM32H7.STM32H723;

public static class H723UartRoute
{
    // STM32H723 alternate-function table: PA9/PA10 carry USART1 TX/RX on AF7.
    public static uint UartAlternateFunction(this PartSelection chip, Peripheral peripheral, ChipPin tx, ChipPin rx)
    {
        if (peripheral == H723Common.USART1 && tx.Part == chip && rx.Part == chip &&
            tx.Name == "PA9" && rx.Name == "PA10")
            return 7;
        throw new InvalidDataException("OSCFG_REFERENCE: unknown H723 UART pin alternate function");
    }

    public static void ValidateUart(this PartSelection chip, Peripheral peripheral, ChipPin tx, ChipPin rx, UartInit init)
    {
        ArgumentNullException.ThrowIfNull(peripheral);
        ArgumentNullException.ThrowIfNull(tx);
        ArgumentNullException.ThrowIfNull(rx);
        ArgumentNullException.ThrowIfNull(init);
        if (!ReferenceEquals(peripheral, H723Common.USART1) ||
            !ReferenceEquals(init.Mode, UartModeChoice.UART_MODE_TX_RX) ||
            !ReferenceEquals(init.HwFlowCtl, UartHwFlowCtlChoice.UART_HWCONTROL_NONE))
            throw new InvalidDataException("OSCFG_REFERENCE: USART1 requires TX/RX without hardware flow control");
        if (tx.Part != chip || rx.Part != chip ||
            !tx.Signals.Contains(peripheral.Name + "_TX") ||
            !rx.Signals.Contains(peripheral.Name + "_RX"))
            throw new InvalidDataException("OSCFG_REFERENCE: UART pins do not belong to the selected part/instance route");
        _ = HalFieldProjector.Uart(init);
    }
}
