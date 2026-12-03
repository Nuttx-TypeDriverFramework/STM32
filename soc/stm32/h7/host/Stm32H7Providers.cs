using CSConfig.Hardware;

namespace ST.STM32.STM32H7.Host;

public enum Stm32H7GpioPinMode
{
    Input = 0,
    OutputPushPull = 1,
    OutputOpenDrain = 2,
    AlternatePushPull = 3,
    AlternateOpenDrain = 4
}

public sealed record Stm32H7ProviderNode(string Symbol, string Header, ResourceKind Kind, CValue? ConfigSchema = null) : IProviderNode
{
    public CType ConfigType => new($"{Symbol}_config_t", Header);
}

public static class Stm32H7Providers
{
    internal const string VariantHeader = "<arch/chip/stm32h7_variant.h>";
    internal const string RccHeader = "<arch/chip/stm32h7_rcc.h>";
    internal const string GpioHeader = "<arch/chip/stm32h7_gpio.h>";
    internal const string IrqHeader = "<arch/chip/stm32h7_irq.h>";
    internal const string DmaHeader = "<arch/chip/stm32h7_dma.h>";
    internal const string HalHeader = "<stm32h7xx_hal.h>";
    internal const string LlBusHeader = "<stm32h7xx_ll_bus.h>";

    internal static readonly CType PinEntryType = new("stm32h7_pin_hw_entry", GpioHeader);
    internal static readonly CType DmaRouteType = new("stm32h7_dma_route_hw_config", DmaHeader);

    internal static readonly CStruct PinEntrySchema = new(
        PinEntryType,
        [
            new CField("port", new CIdent("GPIOA_BASE", HalHeader, 0x58020000UL, CIntKind.UIntPtr)),
            new CField("pin_mask", new CIdent("GPIO_PIN_0", HalHeader, 1UL, CIntKind.U32)),
            new CField("port_index", new CInt(0, CIntKind.U32)),
            new CField("pin_id", new CInt(0, CIntKind.U32)),
            new CField("mode", new CIdent("GPIO_MODE_AF_PP", HalHeader, 2UL, CIntKind.U32)),
            new CField("pull", new CIdent("GPIO_PULLUP", HalHeader, 1UL, CIntKind.U32)),
            new CField("speed", new CIdent("GPIO_SPEED_FREQ_VERY_HIGH", HalHeader, 3UL, CIntKind.U32)),
            new CField("alternate", new CInt(0, CIntKind.U32)),
            new CField("analog_switch", new CBool(false))
        ]);

    internal static readonly CStruct DmaRouteSchema = new(
        DmaRouteType,
        [
            new CField("controller", new CIdent("DMA1_BASE", HalHeader, 0x40020000UL, CIntKind.UIntPtr)),
            new CField("stream", new CIdent("DMA1_Stream0_BASE", HalHeader, 0x40020010UL, CIntKind.UIntPtr)),
            new CField("stream_number", new CInt(0, CIntKind.U32)),
            new CField("master_id", new CInt(PartSelection.Dma1MasterId, CIntKind.U32)),
            new CField("request", new CInt(0, CIntKind.U32)),
            new CField("priority", new CIdent("DMA_PRIORITY_LOW", HalHeader, 0UL, CIntKind.U32)),
            new CField("irqn", new CInt(0, CIntKind.I32)),
            new CField("irq_priority", new CInt(8, CIntKind.U8))
        ]);

    private static readonly CStruct RccSchema = new(
        new CType("stm32h7_rcc_config_t", RccHeader),
        [
            new CField("bus_group", new CIdent("STM32H7_LL_BUS_APB2_GRP1", VariantHeader, 7UL, CIntKind.U32)),
            new CField("ll_bus_periph", new CIdent("LL_APB2_GRP1_PERIPH_USART1", LlBusHeader, 16UL, CIntKind.U32)),
            new CField("hal_periph_clk", new CIdent("RCC_PERIPHCLK_USART1", HalHeader, 1UL, CIntKind.U64))
        ]);

    private static readonly CStruct GpioSchema = new(
        new CType("stm32h7_gpio_config_t", GpioHeader),
        [
            new CField("entries", new CArray(PinEntryType,
            [
                PinEntrySchema, PinEntrySchema, PinEntrySchema, PinEntrySchema,
                PinEntrySchema, PinEntrySchema, PinEntrySchema, PinEntrySchema,
                PinEntrySchema, PinEntrySchema, PinEntrySchema, PinEntrySchema,
                PinEntrySchema, PinEntrySchema, PinEntrySchema, PinEntrySchema
            ])),
            new CField("entry_count", new CInt(16, CIntKind.U32))
        ]);

    private static readonly CStruct IrqSchema = new(
        new CType("stm32h7_irq_config_t", IrqHeader),
        [
            new CField("irqn", new CInt(0, CIntKind.I32)),
            new CField("priority", new CInt(8, CIntKind.U8))
        ]);

    public static Stm32H7ProviderNode Rcc { get; } = new("stm32h7_rcc", RccHeader, ResourceKind.Clock, RccSchema);
    public static Stm32H7ProviderNode Gpio { get; } = new("stm32h7_gpio", GpioHeader, ResourceKind.Pin, GpioSchema);
    public static Stm32H7ProviderNode Irq { get; } = new("stm32h7_irq", IrqHeader, ResourceKind.Irq, IrqSchema);
    public static Stm32H7ProviderNode Dma { get; } = new("stm32h7_dma", DmaHeader, ResourceKind.Dma, DmaRouteSchema);

    public static IReadOnlyList<IProviderNode> All { get; } = [Rcc, Gpio, Irq, Dma];

    internal static ulong GpioPortBase(uint portIndex) => 0x58020000UL + portIndex * 0x400UL;

    internal static ulong DmaControllerBase(string controllerName) => controllerName switch
    {
        "DMA1" => 0x40020000UL,
        "DMA2" => 0x40020400UL,
        "BDMA" => 0x58025400UL,
        _ => throw new InvalidDataException($"OSCFG_DMA_EXHAUSTED: Unsupported STM32H7 DMA controller '{controllerName}'.")
    };

    internal static ulong DmaStreamBase(string controllerName, int streamNumber) =>
        DmaControllerBase(controllerName) + 0x10UL + (ulong)streamNumber * 0x18UL;

    internal static (string Macro, ulong Value) GpioModeIdent(Stm32H7GpioPinMode mode) => mode switch
    {
        Stm32H7GpioPinMode.Input => ("GPIO_MODE_INPUT", 0UL),
        Stm32H7GpioPinMode.OutputPushPull => ("GPIO_MODE_OUTPUT_PP", 1UL),
        Stm32H7GpioPinMode.OutputOpenDrain => ("GPIO_MODE_OUTPUT_OD", 17UL),
        Stm32H7GpioPinMode.AlternatePushPull => ("GPIO_MODE_AF_PP", 2UL),
        Stm32H7GpioPinMode.AlternateOpenDrain => ("GPIO_MODE_AF_OD", 18UL),
        _ => throw new InvalidDataException($"OSCFG_PIN_CONFLICT: Unsupported STM32H7 GPIO pin mode '{mode}'.")
    };

    internal static (string Macro, ulong Value) GpioModeIdent(bool alternateFunction, bool openDrain) =>
        GpioModeIdent((alternateFunction, openDrain) switch
        {
            (true, false) => Stm32H7GpioPinMode.AlternatePushPull,
            (true, true) => Stm32H7GpioPinMode.AlternateOpenDrain,
            (false, false) => Stm32H7GpioPinMode.OutputPushPull,
            (false, true) => Stm32H7GpioPinMode.OutputOpenDrain
        });

    internal static (string Macro, ulong Value) GpioPullIdent(int pullKind) => pullKind switch
    {
        0 => ("GPIO_NOPULL", 0UL),
        2 => ("GPIO_PULLDOWN", 2UL),
        _ => ("GPIO_PULLUP", 1UL)
    };

    internal static (string Macro, ulong Value) GpioSpeedIdent(int speedKind) => speedKind switch
    {
        0 => ("GPIO_SPEED_FREQ_LOW", 0UL),
        1 => ("GPIO_SPEED_FREQ_MEDIUM", 1UL),
        2 => ("GPIO_SPEED_FREQ_HIGH", 2UL),
        _ => ("GPIO_SPEED_FREQ_VERY_HIGH", 3UL)
    };

    internal static (string Macro, ulong Value) DmaPriorityIdent(Stm32H7DmaPriority priority) => priority switch
    {
        Stm32H7DmaPriority.Medium => ("DMA_PRIORITY_MEDIUM", 0x10000UL),
        Stm32H7DmaPriority.High => ("DMA_PRIORITY_HIGH", 0x20000UL),
        Stm32H7DmaPriority.VeryHigh => ("DMA_PRIORITY_VERY_HIGH", 0x30000UL),
        _ => ("DMA_PRIORITY_LOW", 0UL)
    };

    internal static CStruct BuildPinEntry(
        ChipPin pin,
        uint alternate,
        Stm32H7GpioPinMode mode,
        int pullKind,
        int speedKind)
    {
        var (modeMacro, modeVal) = GpioModeIdent(mode);
        var (pullMacro, pullVal) = GpioPullIdent(pullKind);
        var (speedMacro, speedVal) = GpioSpeedIdent(speedKind);

        return new CStruct(
            PinEntryType,
            [
                new CField("port", new CIdent(pin.PortMacro + "_BASE", HalHeader, GpioPortBase(pin.PortIndex), CIntKind.UIntPtr)),
                new CField("pin_mask", new CIdent("GPIO_PIN_" + pin.Line, HalHeader, 1UL << (int)pin.Line, CIntKind.U32)),
                new CField("port_index", new CInt(pin.PortIndex, CIntKind.U32)),
                new CField("pin_id", new CInt(pin.PinId, CIntKind.U32)),
                new CField("mode", new CIdent(modeMacro, HalHeader, modeVal, CIntKind.U32)),
                new CField("pull", new CIdent(pullMacro, HalHeader, pullVal, CIntKind.U32)),
                new CField("speed", new CIdent(speedMacro, HalHeader, speedVal, CIntKind.U32)),
                new CField("alternate", new CInt(alternate, CIntKind.U32)),
                new CField("analog_switch", new CBool(pin.IsAnalogSwitchPad))
            ]);
    }

    internal static CStruct BuildPinEntry(
        ChipPin pin,
        uint alternate,
        bool alternateFunction,
        bool openDrain,
        int pullKind,
        int speedKind) =>
        BuildPinEntry(
            pin,
            alternate,
            (alternateFunction, openDrain) switch
            {
                (true, false) => Stm32H7GpioPinMode.AlternatePushPull,
                (true, true) => Stm32H7GpioPinMode.AlternateOpenDrain,
                (false, false) => Stm32H7GpioPinMode.OutputPushPull,
                (false, true) => Stm32H7GpioPinMode.OutputOpenDrain
            },
            pullKind,
            speedKind);

    internal static CStruct BuildDmaRoute(
        ChipDmaStream stream,
        string requestMacro,
        int requestNumber,
        Stm32H7DmaPriority priority,
        byte irqPriority)
    {
        string ctrlName = stream.Controller.Name;
        var (prioMacro, prioVal) = DmaPriorityIdent(priority);
        return new CStruct(
            DmaRouteType,
            [
                new CField("controller", new CIdent(stream.Controller.InstanceMacro + "_BASE", HalHeader, DmaControllerBase(ctrlName), CIntKind.UIntPtr)),
                new CField("stream", new CIdent($"{ctrlName}_Stream{stream.Number}_BASE", HalHeader, DmaStreamBase(ctrlName, stream.Number), CIntKind.UIntPtr)),
                new CField("stream_number", new CInt((ulong)stream.Number, CIntKind.U32)),
                new CField("master_id", new CInt(stream.Controller.MasterId, CIntKind.U32)),
                new CField("request", new CIdent(requestMacro, HalHeader, (ulong)Math.Max(0, requestNumber), CIntKind.U32)),
                new CField("priority", new CIdent(prioMacro, HalHeader, prioVal, CIntKind.U32)),
                new CField("irqn", new CIdent($"{ctrlName}_Stream{stream.Number}_IRQn", HalHeader, unchecked((ulong)(long)stream.InterruptNumber), CIntKind.I32)),
                new CField("irq_priority", new CInt(irqPriority, CIntKind.U8))
            ]);
    }
}
