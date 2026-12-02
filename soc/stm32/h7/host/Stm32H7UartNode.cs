using System.Runtime.CompilerServices;
using CSConfig.Hardware;
using CSConfig.NuttX.Families;
using ST.STM32.STM32H7.Hal;

namespace ST.STM32.STM32H7.Host;

public enum UartPinPull { None, Up, Down }
public enum UartPinDrive { PushPull, OpenDrain }
public enum UartPinSpeed { Low = 0, Medium = 1, High = 2, VeryHigh = 3 }
public enum Stm32H7DmaPriority { Low = 0, Medium = 1, High = 2, VeryHigh = 3 }

public readonly record struct UartNvic(byte Uart = 8, byte RxDma = 8, byte TxDma = 8)
{
    public UartNvic() : this(8, 8, 8) { }
}

public sealed class Stm32H7UartNode : UartNodeBase, IDeviceNode
{
    private const string VariantHeader = Stm32H7Providers.VariantHeader;
    private const string UartHeader = "<arch/chip/stm32h7_uart.h>";
    private const string EarlyUartHeader = "<arch/chip/stm32h7_uart_early.h>";
    private const string HalHeader = Stm32H7Providers.HalHeader;
    private const string LlBusHeader = Stm32H7Providers.LlBusHeader;

    private static readonly CType PinEntryType = Stm32H7Providers.PinEntryType;
    private static readonly CType EarlyUartConfigType = new("stm32h7_early_uart_config_t", EarlyUartHeader);

    private static readonly CStruct UartDriverConfigSchema = new(
        new CType("stm32h7_uart_driver_config_t", UartHeader),
        [
            new CField("instance", new CIdent("USART1_BASE", HalHeader, 0x40011000UL, CIntKind.UIntPtr)),
            new CField("instance_number", new CInt(1, CIntKind.U32)),
            new CField("register_base", new CInt(0x40011000UL, CIntKind.Hex32)),
            new CField("hal_periph_clk", new CIdent("RCC_PERIPHCLK_USART1", HalHeader, 1UL, CIntKind.U64)),
            new CField("enable_fifo", new CBool(true)),
            new CField("tx_pin", Stm32H7Providers.PinEntrySchema),
            new CField("rx_pin", Stm32H7Providers.PinEntrySchema),
            new CField("irqn", new CInt(37, CIntKind.I32)),
            new CField("irq_priority", new CInt(8, CIntKind.U8)),
            new CField("rx_dma", Stm32H7Providers.DmaRouteSchema),
            new CField("tx_dma", Stm32H7Providers.DmaRouteSchema)
        ]);

    public static DriverRef DriverRef { get; } = new(
        Symbol: "stm32h7_uart_driver",
        Compatible: "st,stm32h7-uart",
        Header: UartHeader,
        ConfigSymbol: "STM32H7_UART",
        Family: UartFamily.Ref,
        ConfigSchema: UartDriverConfigSchema,
        SupportedMasterMask: (1UL << (int)PartSelection.Dma1MasterId) | (1UL << (int)PartSelection.Dma2MasterId));

    public PartSelection Part { get; }
    public Stm32H7ClockPlanAdapter ClockPlan { get; }
    public UartPeripheral Instance { get; }
    public ChipPin Tx { get; }
    public ChipPin Rx { get; }
    public ChipDmaStream? RxDma { get; }
    public ChipDmaStream? TxDma { get; }
    public UartClockSource KernelSource { get; }
    public uint? ExpectedKernelHz { get; }
    public UartPinPull PinPull { get; }
    public UartPinDrive PinDrive { get; }
    public UartPinSpeed PinSpeed { get; }
    public Stm32H7DmaPriority RxDmaPriority { get; }
    public Stm32H7DmaPriority TxDmaPriority { get; }
    public UartNvic Nvic { get; }

    public Stm32H7UartNode(
        string name,
        PartSelection part,
        Stm32H7ClockPlanAdapter clockPlan,
        UartPeripheral instance,
        ChipPin tx,
        ChipPin rx,
        UartLineConfig? line = null,
        UartRxMode? rxMode = null,
        TransportMode txTransport = TransportMode.Irq,
        TransportMode rxTransport = TransportMode.Irq,
        ChipDmaStream? rxDma = null,
        ChipDmaStream? txDma = null,
        UartClockSource? kernelSource = null,
        uint? expectedKernelHz = null,
        UartPinPull pinPull = UartPinPull.Up,
        UartPinDrive pinDrive = UartPinDrive.PushPull,
        UartPinSpeed pinSpeed = UartPinSpeed.VeryHigh,
        Stm32H7DmaPriority rxDmaPriority = Stm32H7DmaPriority.Low,
        Stm32H7DmaPriority txDmaPriority = Stm32H7DmaPriority.Low,
        UartNvic? nvic = null,
        SourceRef? source = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "")
        : base(
            name,
            line ?? UartFamily.Line(115200),
            rxMode ?? UartRx.Raw(),
            txTransport,
            rxTransport,
            source,
            callerFile,
            callerMember)
    {
        ArgumentNullException.ThrowIfNull(part);
        ArgumentNullException.ThrowIfNull(clockPlan);
        ArgumentNullException.ThrowIfNull(instance);
        ArgumentNullException.ThrowIfNull(tx);
        ArgumentNullException.ThrowIfNull(rx);

        Part = part;
        ClockPlan = clockPlan;
        Instance = instance;
        Tx = tx;
        Rx = rx;
        RxDma = rxDma;
        TxDma = txDma;
        KernelSource = kernelSource ?? (IsApb2Uart(instance.Name) ? UartClockSource.Pclk2 : UartClockSource.Pclk1);
        ExpectedKernelHz = expectedKernelHz;
        PinPull = pinPull;
        PinDrive = pinDrive;
        PinSpeed = pinSpeed;
        RxDmaPriority = rxDmaPriority;
        TxDmaPriority = txDmaPriority;
        Nvic = nvic ?? new UartNvic(8, 8, 8);
    }

    protected override IChip Chip => Part;
    protected override uint? TxDmaMasterId => TxTransport == TransportMode.Dma ? TxDma?.Controller.MasterId : null;
    protected override uint? RxDmaMasterId =>
        (RxTransport == TransportMode.Dma || !IsRxEnabled)
            ? RxDma?.Controller.MasterId
            : null;
    protected override ushort TxDmaAlignBytes => 1;
    protected override ushort RxDmaAlignBytes => 1;
    protected override uint TxDmaMaxStepBytes => 65535u;
    protected override uint RxDmaMaxStepBytes => 65535u;
    public override DriverRef Driver => DriverRef;

    internal CObjectDecl? BuildEarlyUartObject()
    {
        if (Line.Baudrate == 0)
            return null;

        uint af;
        try
        {
            af = Tx.AlternateFunction(Instance.Name + "_TX");
        }
        catch (InvalidDataException)
        {
            return null;
        }

        var (busGroupMacro, busGroupVal, busPeriphMacro, busPeriphVal, periphClkMacro, periphClkVal) =
            ResolveUartBusClock(Instance.Name);
        var (modeMacro, modeVal) = Stm32H7Providers.GpioModeIdent(alternateFunction: true, openDrain: PinDrive == UartPinDrive.OpenDrain);
        var (pullMacro, pullVal) = Stm32H7Providers.GpioPullIdent(MapPullKind(PinPull));
        var (speedMacro, speedVal) = Stm32H7Providers.GpioSpeedIdent((int)PinSpeed);

        var value = new CStruct(
            EarlyUartConfigType,
            [
                new CField("enabled", new CBool(true)),
                new CField("register_base", new CIdent(Instance.InstanceMacro + "_BASE", HalHeader, Instance.RegisterBase, CIntKind.UIntPtr)),
                new CField("baudrate", new CInt(Line.Baudrate, CIntKind.U32)),
                new CField("bus_group", new CIdent(busGroupMacro, VariantHeader, busGroupVal, CIntKind.U32)),
                new CField("ll_bus_periph", new CIdent(busPeriphMacro, LlBusHeader, busPeriphVal, CIntKind.U32)),
                new CField("hal_periph_clk", new CIdent(periphClkMacro, HalHeader, periphClkVal, CIntKind.U64)),
                new CField("tx_port_index", new CInt(Tx.PortIndex, CIntKind.U32)),
                new CField("tx_pin_mask", new CIdent("GPIO_PIN_" + Tx.Line, HalHeader, 1UL << (int)Tx.Line, CIntKind.U32)),
                new CField("tx_pin_id", new CInt(Tx.PinId, CIntKind.U32)),
                new CField("tx_mode", new CIdent(modeMacro, HalHeader, modeVal, CIntKind.U32)),
                new CField("tx_pull", new CIdent(pullMacro, HalHeader, pullVal, CIntKind.U32)),
                new CField("tx_speed", new CIdent(speedMacro, HalHeader, speedVal, CIntKind.U32)),
                new CField("tx_alternate", new CInt(af, CIntKind.U32)),
                new CField("tx_analog_switch", new CBool(Tx.IsAnalogSwitchPad))
            ]);
        return new CObjectDecl("g_stm32h7_early_uart_config", value);
    }

    public override IEnumerable<ResourceUse> Resources
    {
        get
        {
            var (busGroupMacro, busGroupVal, busPeriphMacro, busPeriphVal, periphClkMacro, periphClkVal) =
                ResolveUartBusClock(Instance.Name);
            var clockCfg = new CStruct(
                Stm32H7Providers.Rcc.ConfigType,
                [
                    new CField("bus_group", new CIdent(busGroupMacro, VariantHeader, busGroupVal, CIntKind.U32)),
                    new CField("ll_bus_periph", new CIdent(busPeriphMacro, LlBusHeader, busPeriphVal, CIntKind.U32)),
                    new CField("hal_periph_clk", new CIdent(periphClkMacro, HalHeader, periphClkVal, CIntKind.U64))
                ]);
            yield return new ResourceUse(
                Stm32H7Providers.Rcc,
                clockCfg,
                [
                    new ResourceKey("clock", Instance.Name),
                    new ResourceKey("clock-gate", $"{busGroupVal}:0x{busPeriphVal:X}")
                ]);

            var pinCfg = new CStruct(
                Stm32H7Providers.Gpio.ConfigType,
                [
                    new CField("entries", new CArray(PinEntryType,
                    [
                        BuildPinConfig(Tx, Instance.Name + "_TX"),
                        BuildPinConfig(Rx, Instance.Name + "_RX")
                    ])),
                    new CField("entry_count", new CInt(2, CIntKind.U32))
                ]);
            yield return new ResourceUse(
                Stm32H7Providers.Gpio,
                pinCfg,
                [new ResourceKey("pin", Tx.GpioName), new ResourceKey("pin", Rx.GpioName)]);

            bool needsUartIrq = TxTransport != TransportMode.Poll || (IsRxEnabled && RxTransport != TransportMode.Poll);
            if (needsUartIrq)
            {
                var irqCfg = new CStruct(
                    Stm32H7Providers.Irq.ConfigType,
                    [
                        new CField("irqn", new CIdent(Instance.Name + "_IRQn", HalHeader, unchecked((ulong)(long)Instance.InterruptNumber), CIntKind.I32)),
                        new CField("priority", new CInt(Nvic.Uart, CIntKind.U8))
                    ]);
                yield return new ResourceUse(
                    Stm32H7Providers.Irq,
                    irqCfg,
                    [new ResourceKey("irq", $"IRQ:{Instance.InterruptNumber}")]);
            }

            if (IsRxEnabled && RxTransport == TransportMode.Dma && RxDma is { } rxStream)
            {
                int rxReq = TryDmaRequest(isRx: true);
                yield return new ResourceUse(
                    Stm32H7Providers.Dma,
                    BuildDmaConfig(rxStream, isRx: true, rxReq, RxDmaPriority, Nvic.RxDma),
                    [
                        new ResourceKey("dma-stream", $"{rxStream.Controller.Name}.S{rxStream.Number}"),
                        new ResourceKey("irq", $"IRQ:{rxStream.InterruptNumber}")
                    ]);
            }
            if (TxTransport == TransportMode.Dma && TxDma is { } txStream)
            {
                int txReq = TryDmaRequest(isRx: false);
                yield return new ResourceUse(
                    Stm32H7Providers.Dma,
                    BuildDmaConfig(txStream, isRx: false, txReq, TxDmaPriority, Nvic.TxDma),
                    [
                        new ResourceKey("dma-stream", $"{txStream.Controller.Name}.S{txStream.Number}"),
                        new ResourceKey("irq", $"IRQ:{txStream.InterruptNumber}")
                    ]);
            }
        }
    }

    public override CValue HwConfig
    {
        get
        {
            var (_, _, _, _, periphClkMacro, periphClkVal) = ResolveUartBusClock(Instance.Name);
            return new CStruct(
                Driver.ConfigType,
                [
                    new CField("instance", new CIdent(Instance.InstanceMacro + "_BASE", HalHeader, Instance.RegisterBase, CIntKind.UIntPtr)),
                    new CField("instance_number", new CInt(Instance.InstanceNumber, CIntKind.U32)),
                    new CField("register_base", new CInt(Instance.RegisterBase, CIntKind.Hex32)),
                    new CField("hal_periph_clk", new CIdent(periphClkMacro, HalHeader, periphClkVal, CIntKind.U64)),
                    new CField("enable_fifo", new CBool(true)),
                    new CField("tx_pin", BuildPinConfig(Tx, Instance.Name + "_TX")),
                    new CField("rx_pin", BuildPinConfig(Rx, Instance.Name + "_RX")),
                    new CField("irqn", new CIdent(Instance.Name + "_IRQn", HalHeader, unchecked((ulong)(long)Instance.InterruptNumber), CIntKind.I32)),
                    new CField("irq_priority", new CInt(Nvic.Uart, CIntKind.U8)),
                    new CField("rx_dma", IsRxEnabled && RxTransport == TransportMode.Dma && RxDma is { } rx ? BuildDmaConfig(rx, isRx: true, TryDmaRequest(true), RxDmaPriority, Nvic.RxDma) : CNull.Value),
                    new CField("tx_dma", TxTransport == TransportMode.Dma && TxDma is { } tx ? BuildDmaConfig(tx, isRx: false, TryDmaRequest(false), TxDmaPriority, Nvic.TxDma) : CNull.Value),
                ]);
        }
    }

    public override void Validate(ValidationContext ctx)
    {
        ArgumentNullException.ThrowIfNull(ctx);
        base.Validate(ctx);

        if (Tx.GpioName == Rx.GpioName)
        {
            ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                $"UART '{Name}' TX and RX cannot use the same GPIO line '{Tx.GpioName}'.");
        }

        bool afOk = true;
        try
        {
            _ = Tx.AlternateFunction(Instance.Name + "_TX");
        }
        catch (InvalidDataException ex)
        {
            afOk = false;
            ctx.Error(Source, "OSCFG_PIN_CONFLICT", Stm32H7ClockPlanAdapter.StripOscfgPrefix(ex.Message));
        }

        try
        {
            _ = Rx.AlternateFunction(Instance.Name + "_RX");
        }
        catch (InvalidDataException ex)
        {
            afOk = false;
            ctx.Error(Source, "OSCFG_PIN_CONFLICT", Stm32H7ClockPlanAdapter.StripOscfgPrefix(ex.Message));
        }

        try
        {
            var initLine = Line.Baudrate > 0 ? Line : Line with { Baudrate = 115200 };
            Part.ValidateUart(Instance, Tx, Rx, ToUartInit(initLine));
            if (afOk)
                _ = Part.UartAlternateFunction(Instance, Tx, Rx);
        }
        catch (InvalidDataException ex)
        {
            if (!afOk && ex.Message.Contains("UART pins do not belong", StringComparison.Ordinal))
            {
                // Already reported per-pin AF error(s) above.
            }
            else
            {
                bool usesAnyDma = TxTransport == TransportMode.Dma || (IsRxEnabled && RxTransport == TransportMode.Dma);
                string category = ex.Message.StartsWith("OSCFG_CLOCK:", StringComparison.Ordinal)
                    ? "OSCFG_CLOCK_CONFLICT"
                    : ex.Message.Contains("LPUART1", StringComparison.Ordinal)
                        ? (usesAnyDma ? "OSCFG_DMA_EXHAUSTED" : "OSCFG_CLOCK_CONFLICT")
                        : ex.Message.Contains("mixed chip instances", StringComparison.Ordinal)
                            ? "OSCFG_TOPOLOGY"
                            : "OSCFG_PIN_CONFLICT";
                ctx.Error(Source, category, Stm32H7ClockPlanAdapter.StripOscfgPrefix(ex.Message));
            }
        }

        if (!Enum.IsDefined(PinPull) || !Enum.IsDefined(PinDrive) || !Enum.IsDefined(PinSpeed))
        {
            ctx.Error(Source, "OSCFG_PIN_CONFLICT", $"UART '{Name}' has an invalid GPIO electrical configuration.");
        }

        if (!Enum.IsDefined(RxDmaPriority) || !Enum.IsDefined(TxDmaPriority))
        {
            ctx.Error(Source, "OSCFG_DMA_EXHAUSTED", $"UART '{Name}' has an invalid DMA priority.");
        }

        bool hasRxDma = IsRxEnabled && RxTransport == TransportMode.Dma && RxDma is not null;
        bool hasTxDma = TxTransport == TransportMode.Dma && TxDma is not null;
        if (Nvic.Uart is < 8 or > 15 ||
            (hasRxDma && Nvic.RxDma is < 8 or > 15) ||
            (hasTxDma && Nvic.TxDma is < 8 or > 15))
        {
            ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                $"UART '{Name}' NVIC and DMA IRQ priorities must be within NuttX normal priority levels 8..15.");
        }

        bool ValidStream(ChipDmaStream? s) => s is not null && (s.Controller == Part.DMA1 || s.Controller == Part.DMA2);
        if (IsRxEnabled && RxTransport == TransportMode.Dma && RxDma is not null)
        {
            if (!ValidStream(RxDma))
            {
                ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                    $"UART '{Name}' RX DMA stream must belong to DMA1 or DMA2.");
            }
            else
            {
                try { _ = Instance.RxDmaRequestNumber; }
                catch (InvalidDataException ex)
                {
                    ctx.Error(Source, "OSCFG_DMA_EXHAUSTED", Stm32H7ClockPlanAdapter.StripOscfgPrefix(ex.Message));
                }
            }
        }

        if (TxTransport == TransportMode.Dma && TxDma is not null)
        {
            if (!ValidStream(TxDma))
            {
                ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                    $"UART '{Name}' TX DMA stream must belong to DMA1 or DMA2.");
            }
            else
            {
                try { _ = Instance.TxDmaRequestNumber; }
                catch (InvalidDataException ex)
                {
                    ctx.Error(Source, "OSCFG_DMA_EXHAUSTED", Stm32H7ClockPlanAdapter.StripOscfgPrefix(ex.Message));
                }
            }
        }

        if (hasRxDma && hasTxDma && RxDma == TxDma)
        {
            ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                $"UART '{Name}' RX and TX must use distinct DMA streams.");
        }

        string muxGroup = Instance.Name == "LPUART1"
            ? "Lpuart1"
            : IsApb2Uart(Instance.Name) ? "Usart16910" : "Usart234578";
        ctx.CheckConsistentValue(
            new ResourceKey("clock-mux", muxGroup),
            KernelSource.ToString(),
            Source,
            ownerLabel: Name,
            conflictCategory: "OSCFG_CLOCK_CONFLICT");

        if (ClockPlan.HasZeroDivider())
        {
            ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                $"UART '{Name}' cannot compute kernel frequency because the clock plan contains a zero divider.");
        }
        else
        {
            try
            {
                uint kernelHz = ClockPlan.Plan.UartKernelHz(Instance, KernelSource);
                if (ExpectedKernelHz is uint expected && expected != kernelHz)
                {
                    ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                        $"UART '{Name}' expected kernel frequency {expected} Hz, actual {kernelHz} Hz.");
                }
                else if (Line.Baudrate > 0)
                {
                    if ((ulong)kernelHz < 16UL * Line.Baudrate || (ulong)kernelHz > 65535UL * Line.Baudrate)
                    {
                        ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                            $"UART '{Name}' kernel frequency {kernelHz} Hz cannot achieve {Line.Baudrate} bps within hardware divisor range.");
                    }
                    else
                    {
                        ulong baud = Line.Baudrate;
                        ulong divisor = (kernelHz + baud / 2UL) / baud;
                        ulong actual = (kernelHz + divisor / 2UL) / divisor;
                        ulong diff = actual > baud ? actual - baud : baud - actual;
                        if (100UL * diff > 2UL * baud)
                        {
                            ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                                $"UART '{Name}' baudrate error for {Line.Baudrate} bps exceeds 2% at kernel frequency {kernelHz} Hz.");
                        }
                    }
                }
            }
            catch (InvalidDataException ex)
            {
                ctx.Error(Source, "OSCFG_CLOCK_CONFLICT", Stm32H7ClockPlanAdapter.StripOscfgPrefix(ex.Message));
            }
        }
    }

    private CStruct BuildPinConfig(ChipPin pin, string signal)
    {
        uint af = 0;
        try { af = pin.AlternateFunction(signal); }
        catch (InvalidDataException) { }

        return Stm32H7Providers.BuildPinEntry(
            pin,
            af,
            alternateFunction: true,
            openDrain: PinDrive == UartPinDrive.OpenDrain,
            pullKind: MapPullKind(PinPull),
            speedKind: (int)PinSpeed);
    }

    private CStruct BuildDmaConfig(ChipDmaStream stream, bool isRx, int requestNumber, Stm32H7DmaPriority priority, byte irqPriority) =>
        Stm32H7Providers.BuildDmaRoute(
            stream,
            $"DMA_REQUEST_{Instance.Name}_{(isRx ? "RX" : "TX")}",
            requestNumber,
            priority,
            irqPriority);

    private int TryDmaRequest(bool isRx)
    {
        try { return isRx ? Instance.RxDmaRequestNumber : Instance.TxDmaRequestNumber; }
        catch (InvalidDataException) { return 0; }
    }

    private static int MapPullKind(UartPinPull pull) => pull switch
    {
        UartPinPull.None => 0,
        UartPinPull.Down => 2,
        _ => 1
    };

    private static bool IsApb2Uart(string instance) =>
        instance is "USART1" or "USART6" or "UART9" or "USART10";

    private static (string BusGroupMacro, ulong BusGroupVal, string BusPeriphMacro, ulong BusPeriphVal, string PeriphClkMacro, ulong PeriphClkVal)
        ResolveUartBusClock(string instanceName) => instanceName switch
        {
            "USART1"  => ("STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_USART1",  1UL << 4,  "RCC_PERIPHCLK_USART1",  1UL),
            "USART6"  => ("STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_USART6",  1UL << 5,  "RCC_PERIPHCLK_USART6",  1UL),
            "UART9"   => ("STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_UART9",   1UL << 6,  "RCC_PERIPHCLK_UART9",   1UL),
            "USART10" => ("STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_USART10", 1UL << 7,  "RCC_PERIPHCLK_USART10", 1UL),
            "USART2"  => ("STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_USART2",  1UL << 17, "RCC_PERIPHCLK_USART2",  2UL),
            "USART3"  => ("STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_USART3",  1UL << 18, "RCC_PERIPHCLK_USART3",  2UL),
            "UART4"   => ("STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_UART4",   1UL << 19, "RCC_PERIPHCLK_UART4",   2UL),
            "UART5"   => ("STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_UART5",   1UL << 20, "RCC_PERIPHCLK_UART5",   2UL),
            "UART7"   => ("STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_UART7",   1UL << 30, "RCC_PERIPHCLK_UART7",   2UL),
            "UART8"   => ("STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_UART8",   1UL << 31, "RCC_PERIPHCLK_UART8",   2UL),
            "LPUART1" => ("STM32H7_LL_BUS_APB4_GRP1", 9UL, "LL_APB4_GRP1_PERIPH_LPUART1", 1UL << 3,  "RCC_PERIPHCLK_LPUART1", 4UL),
            _ => throw new InvalidDataException($"OSCFG_CLOCK_CONFLICT: Unsupported STM32H7 UART instance '{instanceName}'.")
        };

    private static UartInit ToUartInit(UartLineConfig line) => new()
    {
        BaudRate = line.Baudrate,
        WordLength = line.DataBits switch
        {
            7 when line.Parity == UartParity.None => UartWordLengthChoice.UART_WORDLENGTH_7B,
            7 => UartWordLengthChoice.UART_WORDLENGTH_8B,
            8 when line.Parity == UartParity.None => UartWordLengthChoice.UART_WORDLENGTH_8B,
            8 => UartWordLengthChoice.UART_WORDLENGTH_9B,
            _ => UartWordLengthChoice.UART_WORDLENGTH_8B
        },
        StopBits = line.StopHalfBits switch
        {
            1 => UartStopBitsChoice.UART_STOPBITS_0_5,
            2 => UartStopBitsChoice.UART_STOPBITS_1,
            3 => UartStopBitsChoice.UART_STOPBITS_1_5,
            4 => UartStopBitsChoice.UART_STOPBITS_2,
            _ => UartStopBitsChoice.UART_STOPBITS_1
        },
        Parity = line.Parity switch
        {
            UartParity.Even => UartParityChoice.UART_PARITY_EVEN,
            UartParity.Odd => UartParityChoice.UART_PARITY_ODD,
            _ => UartParityChoice.UART_PARITY_NONE
        },
        Mode = UartModeChoice.UART_MODE_TX_RX,
        HwFlowCtl = UartHwFlowCtlChoice.UART_HWCONTROL_NONE,
        OverSampling = UartOverSamplingChoice.UART_OVERSAMPLING_16,
        OneBitSampling = UartOneBitSamplingChoice.UART_ONE_BIT_SAMPLE_DISABLE,
        ClockPrescaler = UartClockPrescalerChoice.UART_PRESCALER_DIV1
    };
}

public static class Stm32H7Uart
{
    public static Stm32H7UartNode Create(
        string name,
        PartSelection part,
        Stm32H7ClockPlanAdapter clockPlan,
        UartPeripheral instance,
        ChipPin tx,
        ChipPin rx,
        UartLineConfig? line = null,
        UartRxMode? rxMode = null,
        TransportMode txTransport = TransportMode.Irq,
        TransportMode rxTransport = TransportMode.Irq,
        ChipDmaStream? rxDma = null,
        ChipDmaStream? txDma = null,
        UartClockSource? kernelSource = null,
        uint? expectedKernelHz = null,
        UartPinPull pinPull = UartPinPull.Up,
        UartPinDrive pinDrive = UartPinDrive.PushPull,
        UartPinSpeed pinSpeed = UartPinSpeed.VeryHigh,
        Stm32H7DmaPriority rxDmaPriority = Stm32H7DmaPriority.Low,
        Stm32H7DmaPriority txDmaPriority = Stm32H7DmaPriority.Low,
        UartNvic? nvic = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "") =>
        new(
            name,
            part,
            clockPlan,
            instance,
            tx,
            rx,
            line,
            rxMode,
            txTransport,
            rxTransport,
            rxDma,
            txDma,
            kernelSource,
            expectedKernelHz,
            pinPull,
            pinDrive,
            pinSpeed,
            rxDmaPriority,
            txDmaPriority,
            nvic,
            new SourceRef(callerFile, callerMember));

    public static DriverSupport Support(
        uint maxDevices = 1,
        TransportMode txTransport = TransportMode.Irq,
        TransportMode rxTransport = TransportMode.Irq,
        uint? rxBytes = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "") =>
        UartFamily.Support(Stm32H7UartNode.DriverRef, maxDevices, txTransport, rxTransport, rxBytes, callerFile, callerMember);
}
