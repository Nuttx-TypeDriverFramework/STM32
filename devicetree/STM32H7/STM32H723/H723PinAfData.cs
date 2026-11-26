using System.Collections.Frozen;

namespace ST.STM32.STM32H7.STM32H723;

// Pin alternate-function table imported from ST STM32_open_pin_data,
// mcu/IP/GPIO-STM32H72_gpio_v1_0_Modes.xml
// SHA256 3589056b6537a909d273b6cd2a3acc3fe3faf8c07139ab02f95309ca0ee4c0bd
public static class H723PinAfData
{
    public static readonly FrozenDictionary<(string Pin, string Signal), byte> Signals =
        new KeyValuePair<(string Pin, string Signal), byte>[]
        {
            new(("PA11", "UART4_RX"), 6),
            new(("PA1", "UART4_RX"), 8),
            new(("PB8", "UART4_RX"), 8),
            new(("PC11", "UART4_RX"), 8),
            new(("PD0", "UART4_RX"), 8),
            new(("PH14", "UART4_RX"), 8),
            new(("PA12", "UART4_TX"), 6),
            new(("PA0", "UART4_TX"), 8),
            new(("PB9", "UART4_TX"), 8),
            new(("PC10", "UART4_TX"), 8),
            new(("PD1", "UART4_TX"), 8),
            new(("PH13", "UART4_TX"), 8),
            new(("PD2", "UART5_RX"), 8),
            new(("PB12", "UART5_RX"), 14),
            new(("PB5", "UART5_RX"), 14),
            new(("PC12", "UART5_TX"), 8),
            new(("PB13", "UART5_TX"), 14),
            new(("PB6", "UART5_TX"), 14),
            new(("PE7", "UART7_RX"), 7),
            new(("PF6", "UART7_RX"), 7),
            new(("PA8", "UART7_RX"), 11),
            new(("PB3", "UART7_RX"), 11),
            new(("PE8", "UART7_TX"), 7),
            new(("PF7", "UART7_TX"), 7),
            new(("PA15", "UART7_TX"), 11),
            new(("PB4", "UART7_TX"), 11),
            new(("PE0", "UART8_RX"), 8),
            new(("PJ9", "UART8_RX"), 8),
            new(("PE1", "UART8_TX"), 8),
            new(("PJ8", "UART8_TX"), 8),
            new(("PD14", "UART9_RX"), 11),
            new(("PG0", "UART9_RX"), 11),
            new(("PD15", "UART9_TX"), 11),
            new(("PG1", "UART9_TX"), 11),
            new(("PE2", "USART10_RX"), 4),
            new(("PG11", "USART10_RX"), 4),
            new(("PG12", "USART10_TX"), 4),
            new(("PE3", "USART10_TX"), 11),
            new(("PB15", "USART1_RX"), 4),
            new(("PA10", "USART1_RX"), 7),
            new(("PB7", "USART1_RX"), 7),
            new(("PB14", "USART1_TX"), 4),
            new(("PA9", "USART1_TX"), 7),
            new(("PB6", "USART1_TX"), 7),
            new(("PA3", "USART2_RX"), 7),
            new(("PD6", "USART2_RX"), 7),
            new(("PA2", "USART2_TX"), 7),
            new(("PD5", "USART2_TX"), 7),
            new(("PB11", "USART3_RX"), 7),
            new(("PC11", "USART3_RX"), 7),
            new(("PD9", "USART3_RX"), 7),
            new(("PB10", "USART3_TX"), 7),
            new(("PC10", "USART3_TX"), 7),
            new(("PD8", "USART3_TX"), 7),
            new(("PC7", "USART6_RX"), 7),
            new(("PG9", "USART6_RX"), 7),
            new(("PC6", "USART6_TX"), 7),
            new(("PG14", "USART6_TX"), 7),
        }.ToFrozenDictionary();

    public static uint Lookup(ChipPin pin, string signal)
    {
        if (!pin.Signals.Contains(signal))
            throw new InvalidDataException($"OSCFG_REFERENCE: {pin.Name} does not carry {signal} on {pin.Part.Part}.");
        return Signals.TryGetValue((pin.GpioName, signal), out byte af)
            ? af
            : throw new InvalidDataException($"OSCFG_REFERENCE: unknown H723 AF for {pin.Name}/{signal}.");
    }
}
