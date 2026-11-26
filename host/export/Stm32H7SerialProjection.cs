using System.Globalization;
using Nuttx.DeviceTree;

namespace ST.STM32.STM32H7.Host;

public sealed record Stm32H7PinConfig(uint Port, uint Pin, uint Af, uint Pull, uint OpenDrain, uint Speed);
public sealed record Stm32H7DmaConfig(uint Controller, uint Stream, uint Request, uint Priority, uint IrqLevel);
public sealed record Stm32H7SerialConfig(uint UartInstance, uint RegisterBase, uint Baud, uint DataBits,
    uint Parity, uint StopHalfBits, uint Oversampling, uint Prescaler, uint OneBitSampling, uint IrqLevel,
    uint RxTransport, uint TxTransport, Stm32H7PinConfig TxPin, Stm32H7PinConfig RxPin,
    Stm32H7DmaConfig RxDma, Stm32H7DmaConfig TxDma)
{
    public uint[] Cells => [UartInstance, Baud, DataBits, Parity, StopHalfBits, Oversampling,
        Prescaler, OneBitSampling, IrqLevel, RxTransport, TxTransport,
        TxPin.Port, TxPin.Pin, TxPin.Af, TxPin.Pull, TxPin.OpenDrain, TxPin.Speed,
        RxPin.Port, RxPin.Pin, RxPin.Af, RxPin.Pull, RxPin.OpenDrain, RxPin.Speed,
        RxDma.Controller, RxDma.Stream, RxDma.Request, RxDma.Priority, RxDma.IrqLevel,
        TxDma.Controller, TxDma.Stream, TxDma.Request, TxDma.Priority, TxDma.IrqLevel];
}

public static class Stm32H7SerialProjection
{
    internal static readonly string[] DmaPriorities =
        ["DMA_PRIORITY_LOW", "DMA_PRIORITY_MEDIUM", "DMA_PRIORITY_HIGH", "DMA_PRIORITY_VERY_HIGH"];

    public static (string Field, string Option)[] DmaInit(bool rx, string request, string priority) =>
    [
        ("Request", request), ("Direction", rx ? "DMA_PERIPH_TO_MEMORY" : "DMA_MEMORY_TO_PERIPH"),
        ("PeriphInc", "DMA_PINC_DISABLE"), ("MemInc", "DMA_MINC_ENABLE"),
        ("PeriphDataAlignment", "DMA_PDATAALIGN_BYTE"), ("MemDataAlignment", "DMA_MDATAALIGN_BYTE"),
        ("Mode", "DMA_NORMAL"), ("Priority", priority),
        ("FIFOMode", rx ? "DMA_FIFOMODE_DISABLE" : "DMA_FIFOMODE_ENABLE"),
        ("FIFOThreshold", "DMA_FIFO_THRESHOLD_FULL"),
        ("MemBurst", "DMA_MBURST_SINGLE"), ("PeriphBurst", "DMA_PBURST_SINGLE")
    ];

    public static string HalGpioPort(PinSelection p) =>
        p.Name.Length >= 3 && p.Name[0] == 'P' && p.Name[1] is >= 'A' and <= 'K'
            ? "GPIO" + p.Name[1]
            : throw new InvalidDataException($"Invalid GPIO pin {p.Name}.");

    public static uint GpioPortIndex(PinSelection p) =>
        p.Name.Length >= 3 && p.Name[0] == 'P' && p.Name[1] is >= 'A' and <= 'K'
            ? (uint)(p.Name[1] - 'A')
            : throw new InvalidDataException($"Invalid GPIO pin {p.Name}.");

    public static string HalGpioPinMask(PinSelection p) =>
        p.Name.Length >= 3 ? "GPIO_PIN_" + p.Name[2..] : throw new InvalidDataException($"Invalid GPIO pin {p.Name}.");

    public static string LlGpioAhb4Periph(PinSelection p) =>
        "LL_AHB4_GRP1_PERIPH_" + HalGpioPort(p);

    public static string HalPinMode(PinSelection p) => p.Drive switch
    {
        "PushPull" => "GPIO_MODE_AF_PP",
        "OpenDrain" => "GPIO_MODE_AF_OD",
        _ => throw new InvalidDataException("OSCFG_REFERENCE: invalid UART pin drive")
    };

    public static string HalPinPull(PinSelection p) => p.Pull switch
    {
        "None" => "GPIO_NOPULL",
        "Up" => "GPIO_PULLUP",
        "Down" => "GPIO_PULLDOWN",
        _ => throw new InvalidDataException("OSCFG_REFERENCE: invalid UART pin pull")
    };

    public static string HalPinSpeed(PinSelection p) => p.Slew switch
    {
        0 => "GPIO_SPEED_FREQ_LOW",
        1 => "GPIO_SPEED_FREQ_MEDIUM",
        2 => "GPIO_SPEED_FREQ_HIGH",
        3 => "GPIO_SPEED_FREQ_VERY_HIGH",
        _ => throw new InvalidDataException("OSCFG_REFERENCE: invalid UART pin speed")
    };

    public static string HalPinAlternate(PinSelection p, string uartInstance) =>
        "GPIO_AF" + p.Function.ToString(CultureInfo.InvariantCulture) + "_" + uartInstance;

    public static bool IsApb2Uart(string instance) =>
        instance is "USART1" or "USART6" or "UART9" or "USART10";

    public static string LlUartBusGroup(string instance) =>
        IsApb2Uart(instance) ? "STM32H7_LL_BUS_APB2_GRP1" : "STM32H7_LL_BUS_APB1_GRP1";

    public static string LlUartBusPeriph(string instance) =>
        (IsApb2Uart(instance) ? "LL_APB2_GRP1_PERIPH_" : "LL_APB1_GRP1_PERIPH_") + instance;

    public static string HalUartPeriphClk(string instance) =>
        "RCC_PERIPHCLK_" + instance;

    public static string LlDmaAhb1Periph(DmaSelection dma) =>
        "LL_AHB1_GRP1_PERIPH_" + dma.Controller;

    public static string LlDmaStream(DmaSelection dma) =>
        "LL_DMA_STREAM_" + dma.Stream.ToString(CultureInfo.InvariantCulture);

    public static string HalUartWordLength(uint dataBits, string parity) => (dataBits, parity) switch
    {
        (7u, "none") => "UART_WORDLENGTH_7B",
        (7u, _) => "UART_WORDLENGTH_8B",
        (8u, "none") => "UART_WORDLENGTH_8B",
        (8u, _) => "UART_WORDLENGTH_9B",
        _ => throw new InvalidDataException($"Unsupported STM32H7 UART word length ({dataBits}, {parity}).")
    };

    public static string HalUartStopBits(uint stopHalfBits) => stopHalfBits switch
    {
        2u => "UART_STOPBITS_1",
        3u => "UART_STOPBITS_1_5",
        4u => "UART_STOPBITS_2",
        _ => throw new InvalidDataException($"Unsupported STM32H7 UART stop bits: {stopHalfBits}.")
    };

    public static string HalUartParity(string parity) => parity switch
    {
        "none" => "UART_PARITY_NONE",
        "even" => "UART_PARITY_EVEN",
        "odd" => "UART_PARITY_ODD",
        _ => throw new InvalidDataException($"Unsupported STM32H7 UART parity: {parity}.")
    };

    public static string HalUartFlowControl(string flow) => flow switch
    {
        "none" => "UART_HWCONTROL_NONE",
        "rts-cts" => "UART_HWCONTROL_RTS_CTS",
        _ => throw new InvalidDataException($"Unsupported STM32H7 UART flow control: {flow}.")
    };

    private static uint DmaPriorityNumber(string macro)
    {
        int level = Array.IndexOf(DmaPriorities, macro);
        return level >= 0 ? (uint)level : throw new InvalidDataException("Invalid DMA priority.");
    }

    public static uint ParseInstanceNumber(string instance)
    {
        if (instance.StartsWith("USART", StringComparison.Ordinal) &&
            uint.TryParse(instance.AsSpan(5), NumberStyles.None, CultureInfo.InvariantCulture, out uint usart) &&
            usart is >= 1 and <= 10)
            return usart;
        if (instance.StartsWith("UART", StringComparison.Ordinal) &&
            uint.TryParse(instance.AsSpan(4), NumberStyles.None, CultureInfo.InvariantCulture, out uint uart) &&
            uart is >= 4 and <= 9)
            return uart;
        throw new InvalidDataException($"Unsupported STM32H7 UART instance {instance}.");
    }

    public static IReadOnlyDictionary<string, string> Options(PlatformHardware hardware, UartDeviceNode uart) =>
        (uart.Hal ?? (hardware.Nodes.OfType<UartDeviceNode>().Count() == 1 ? hardware.VendorHal : null) ??
            throw new InvalidDataException($"Missing HAL selections for {uart.Instance}."))
        .ToDictionary(f => f.Field, f => f.Option, StringComparer.Ordinal);

    public static Stm32H7SerialConfig Project(PlatformHardware hardware, UartDeviceNode uart)
    {
        var hal = Options(hardware, uart);
        static uint Suffix(string value, string prefix) =>
            value.StartsWith(prefix, StringComparison.Ordinal) &&
            uint.TryParse(value.AsSpan(prefix.Length), NumberStyles.None, CultureInfo.InvariantCulture, out uint n)
                ? n : throw new InvalidDataException($"Invalid STM32H7 selection {value} for {prefix}.");
        static uint Transport(string value) => value switch
        {
            "pio" => 1, "irq" => 2, "dma" => 3, _ => throw new InvalidDataException("Invalid UART transport.")
        };
        static Stm32H7PinConfig Pin(PinSelection p)
        {
            if (p.Name.Length < 3 || p.Name[0] != 'P' || p.Name[1] is < 'A' or > 'K')
                throw new InvalidDataException($"Invalid GPIO pin {p.Name}.");
            return new((uint)(p.Name[1] - 'A'), Suffix(p.Name, p.Name[..2]), p.Function,
                p.Pull switch { "None" => 0u, "Up" => 1u, "Down" => 2u, _ => throw new InvalidDataException("Invalid GPIO pull.") },
                p.Drive switch { "PushPull" => 0u, "OpenDrain" => 1u, _ => throw new InvalidDataException("Invalid GPIO drive.") }, p.Slew);
        }
        Stm32H7DmaConfig Dma(DmaSelection dma, string direction, string transport) =>
            transport == "dma" && dma.IsAssigned
                ? new(Suffix(dma.Controller, "DMA"), checked((uint)dma.Stream), checked((uint)dma.RequestNumber),
                      DmaPriorityNumber(hal[$"dma.{direction}.Init.Priority"]), dma.Interrupt.Priority)
                : new(0u, 0u, 0u, 0u, 0u);

        uint instanceId = hal.TryGetValue("uart.PeriphId", out string? periphStr)
            ? uint.Parse(periphStr, CultureInfo.InvariantCulture)
            : ParseInstanceNumber(uart.Instance);
        uint regBase = hal.TryGetValue("uart.RegBase", out string? baseStr)
            ? uint.Parse(baseStr.StartsWith("0x", StringComparison.OrdinalIgnoreCase) ? baseStr.AsSpan(2) : baseStr.AsSpan(),
                baseStr.StartsWith("0x", StringComparison.OrdinalIgnoreCase) ? NumberStyles.HexNumber : NumberStyles.None,
                CultureInfo.InvariantCulture)
            : throw new InvalidDataException($"Missing register base for {uart.Instance}.");

        return new(instanceId, regBase, uart.BaudRate, uart.DataBits,
            uart.Parity switch { "none" => 0u, "even" => 1u, "odd" => 2u, _ => throw new InvalidDataException("Invalid UART parity.") },
            uart.StopHalfBits, Suffix(hal["uart.Init.OverSampling"], "UART_OVERSAMPLING_"),
            Suffix(hal["uart.Init.ClockPrescaler"], "UART_PRESCALER_DIV"),
            hal["uart.Init.OneBitSampling"] switch
            {
                "UART_ONE_BIT_SAMPLE_DISABLE" => 0u,
                "UART_ONE_BIT_SAMPLE_ENABLE" => 1u,
                _ => throw new InvalidDataException("Invalid UART sampling.")
            },
            uart.Interrupt.Priority, Transport(uart.RxTransport), Transport(uart.TxTransport),
            Pin(uart.TxPin), Pin(uart.RxPin), Dma(uart.RxDma, "rx", uart.RxTransport), Dma(uart.TxDma, "tx", uart.TxTransport));
    }

    public static VendorHalSelection[] HalFields(UartDeviceNode uart, uint instanceId, uint registerBase,
        string txPortMacro, string rxPortMacro, string instanceMacro, IReadOnlyDictionary<string, string> line,
        Stm32H7DmaPriority rxPriority, Stm32H7DmaPriority txPriority)
    {
        var fields = new List<VendorHalSelection>();
        void Field(string name, string option) => fields.Add(new(name, option));
        static string Number(uint value) => value.ToString(CultureInfo.InvariantCulture);
        Field("uart.Instance", instanceMacro);
        Field("uart.PeriphId", Number(instanceId));
        Field("uart.RegBase", "0x" + registerBase.ToString("x8", CultureInfo.InvariantCulture));
        foreach (var (name, value) in line)
            Field("uart.Init." + name, value);
        Field("gpio.Port", txPortMacro);
        Field("gpio.RxPort", rxPortMacro);
        Field("gpio.TxPin", HalGpioPinMask(uart.TxPin));
        Field("gpio.RxPin", HalGpioPinMask(uart.RxPin));
        Field("gpio.Mode", HalPinMode(uart.TxPin));
        Field("gpio.RxMode", HalPinMode(uart.RxPin));
        Field("gpio.Pull", HalPinPull(uart.TxPin));
        Field("gpio.RxPull", HalPinPull(uart.RxPin));
        Field("gpio.Speed", HalPinSpeed(uart.TxPin));
        Field("gpio.RxSpeed", HalPinSpeed(uart.RxPin));
        Field("gpio.Alternate", HalPinAlternate(uart.TxPin, uart.Instance));
        Field("gpio.RxAlternate", HalPinAlternate(uart.RxPin, uart.Instance));
        Field("nvic.uart.IRQn", uart.Interrupt.Name + "_IRQn");
        Field("nvic.uart.Priority", Number(uart.Interrupt.Priority));
        foreach (var (name, route, priority) in new[] { ("rx", uart.RxDma, rxPriority), ("tx", uart.TxDma, txPriority) })
        {
            if (!route.IsAssigned)
                continue;
            Field($"nvic.{name}.IRQn", route.Interrupt.Name + "_IRQn");
            Field($"nvic.{name}.Priority", Number(route.Interrupt.Priority));
            Field($"dma.{name}.Instance", route.Interrupt.Name);
            if (!Enum.IsDefined(priority)) throw new InvalidDataException("Invalid DMA priority.");
            foreach (var field in DmaInit(name == "rx", "DMA_REQUEST_" + route.Request, DmaPriorities[(int)priority]))
                Field($"dma.{name}.Init." + field.Field, field.Option);
        }
        return fields.ToArray();
    }
}
