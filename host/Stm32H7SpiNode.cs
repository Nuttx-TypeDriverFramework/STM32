using System.Runtime.CompilerServices;
using CSConfig.Hardware;
using CSConfig.NuttX.Families;

namespace ST.STM32.STM32H7.Host;

public enum SpiPinPull { None = 0, Up = 1, Down = 2 }
public enum SpiPinSpeed { Low = 0, Medium = 1, High = 2, VeryHigh = 3 }

public readonly record struct SpiNvic(byte Spi = 8, byte RxDma = 8, byte TxDma = 8)
{
    public SpiNvic() : this(8, 8, 8) { }
}

public sealed class Stm32H7SpiNode : SpiBusNodeBase
{
    private const string VariantHeader = Stm32H7Providers.VariantHeader;
    private const string SpiHeader = "<arch/chip/stm32h7_spi.h>";
    private const string HalHeader = Stm32H7Providers.HalHeader;
    private const string LlBusHeader = Stm32H7Providers.LlBusHeader;

    private static readonly CStruct SpiDriverConfigSchema = new(
        new CType("stm32h7_spi_driver_config_t", SpiHeader),
        [
            new CField("instance", new CIdent("SPI4_BASE", HalHeader, 0x40013400UL, CIntKind.UIntPtr)),
            new CField("instance_number", new CInt(4, CIntKind.U32)),
            new CField("register_base", new CInt(0x40013400UL, CIntKind.Hex32)),
            new CField("hal_periph_clk", new CIdent("RCC_PERIPHCLK_SPI4", HalHeader, 8192UL, CIntKind.U64)),
            new CField("sck_pin", Stm32H7Providers.PinEntrySchema),
            new CField("miso_pin", Stm32H7Providers.PinEntrySchema),
            new CField("mosi_pin", Stm32H7Providers.PinEntrySchema),
            new CField("irqn", new CInt(84, CIntKind.I32)),
            new CField("irq_priority", new CInt(8, CIntKind.U8)),
            new CField("rx_dma", Stm32H7Providers.DmaRouteSchema),
            new CField("tx_dma", Stm32H7Providers.DmaRouteSchema)
        ]);

    public static DriverRef DriverRef { get; } = new(
        Symbol: "stm32h7_spi_driver",
        Compatible: "st,stm32h7-spi",
        Header: SpiHeader,
        ConfigSymbol: "STM32H7_SPI",
        Family: SpiFamily.Ref,
        ConfigSchema: SpiDriverConfigSchema,
        SupportedMasterMask: (1UL << (int)PartSelection.Dma1MasterId) | (1UL << (int)PartSelection.Dma2MasterId));

    public PartSelection Part { get; }
    public Stm32H7ClockPlanAdapter ClockPlan { get; }
    public SPIPeripheral Instance { get; }
    public ChipPin Sck { get; }
    public ChipPin Miso { get; }
    public ChipPin Mosi { get; }
    public ChipDmaStream? RxDma { get; }
    public ChipDmaStream? TxDma { get; }
    public SpiPinPull PinPull { get; }
    public SpiPinSpeed PinSpeed { get; }
    public Stm32H7DmaPriority RxDmaPriority { get; }
    public Stm32H7DmaPriority TxDmaPriority { get; }
    public SpiNvic Nvic { get; }

    public Stm32H7SpiNode(
        string name,
        PartSelection part,
        Stm32H7ClockPlanAdapter clockPlan,
        SPIPeripheral instance,
        ChipPin sck,
        ChipPin miso,
        ChipPin mosi,
        uint maxHz = 20_000_000,
        TransportMode transport = TransportMode.Irq,
        ChipDmaStream? rxDma = null,
        ChipDmaStream? txDma = null,
        uint maxSessions = 8,
        SpiPinPull pinPull = SpiPinPull.None,
        SpiPinSpeed pinSpeed = SpiPinSpeed.VeryHigh,
        Stm32H7DmaPriority rxDmaPriority = Stm32H7DmaPriority.Medium,
        Stm32H7DmaPriority txDmaPriority = Stm32H7DmaPriority.Medium,
        SpiNvic? nvic = null,
        SourceRef? source = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "")
        : base(
            name,
            maxHz,
            transport,
            maxSessions,
            source,
            callerFile,
            callerMember)
    {
        ArgumentNullException.ThrowIfNull(part);
        ArgumentNullException.ThrowIfNull(clockPlan);
        ArgumentNullException.ThrowIfNull(instance);
        ArgumentNullException.ThrowIfNull(sck);
        ArgumentNullException.ThrowIfNull(miso);
        ArgumentNullException.ThrowIfNull(mosi);

        Part = part;
        ClockPlan = clockPlan;
        Instance = instance;
        Sck = sck;
        Miso = miso;
        Mosi = mosi;
        RxDma = rxDma;
        TxDma = txDma;
        PinPull = pinPull;
        PinSpeed = pinSpeed;
        RxDmaPriority = rxDmaPriority;
        TxDmaPriority = txDmaPriority;
        Nvic = nvic ?? new SpiNvic(8, 8, 8);
    }

    protected override IChip Chip => Part;
    protected override uint? TxDmaMasterId => Transport == TransportMode.Dma ? TxDma?.Controller.MasterId : null;
    protected override uint? RxDmaMasterId => Transport == TransportMode.Dma ? RxDma?.Controller.MasterId : null;
    protected override ushort TxDmaAlignBytes => 1;
    protected override ushort RxDmaAlignBytes => 1;
    protected override uint TxDmaMaxStepBytes => 32768u;
    protected override uint RxDmaMaxStepBytes => 32768u;
    public override DriverRef Driver => DriverRef;

    public override IEnumerable<ResourceUse> Resources
    {
        get
        {
            var clockCfg = new CStruct(
                Stm32H7Providers.Rcc.ConfigType,
                [
                    new CField("bus_group", new CIdent(Instance.BusGroupMacro, VariantHeader, Instance.BusGroupVal, CIntKind.U32)),
                    new CField("ll_bus_periph", new CIdent(Instance.BusPeriphMacro, LlBusHeader, Instance.BusPeriphVal, CIntKind.U32)),
                    new CField("hal_periph_clk", new CIdent(Instance.PeriphClkMacro, HalHeader, Instance.PeriphClkVal, CIntKind.U64))
                ]);
            yield return new ResourceUse(
                Stm32H7Providers.Rcc,
                clockCfg,
                [
                    new ResourceKey("clock", Instance.Name),
                    new ResourceKey("clock-gate", $"{Instance.BusGroupVal}:0x{Instance.BusPeriphVal:X}")
                ]);

            var pinCfg = new CStruct(
                Stm32H7Providers.Gpio.ConfigType,
                [
                    new CField("entries", new CArray(Stm32H7Providers.PinEntryType,
                    [
                        BuildSpiPinEntry(Sck, Instance.Name + "_SCK"),
                        BuildSpiPinEntry(Miso, Instance.Name + "_MISO"),
                        BuildSpiPinEntry(Mosi, Instance.Name + "_MOSI")
                    ])),
                    new CField("entry_count", new CInt(3, CIntKind.U32))
                ]);
            yield return new ResourceUse(
                Stm32H7Providers.Gpio,
                pinCfg,
                [
                    new ResourceKey("pin", Sck.GpioName),
                    new ResourceKey("pin", Miso.GpioName),
                    new ResourceKey("pin", Mosi.GpioName)
                ]);

            if (Transport != TransportMode.Poll)
            {
                var irqCfg = new CStruct(
                    Stm32H7Providers.Irq.ConfigType,
                    [
                        new CField("irqn", new CIdent(Instance.Name + "_IRQn", HalHeader, unchecked((ulong)(long)Instance.InterruptNumber), CIntKind.I32)),
                        new CField("priority", new CInt(Nvic.Spi, CIntKind.U8))
                    ]);
                yield return new ResourceUse(
                    Stm32H7Providers.Irq,
                    irqCfg,
                    [new ResourceKey("irq", $"IRQ:{Instance.InterruptNumber}")]);
            }

            if (Transport == TransportMode.Dma)
            {
                if (RxDma is { } rxStream)
                {
                    int rxReq = Instance.HasDmaRequests ? Instance.RxDmaRequestNumber : 0;
                    yield return new ResourceUse(
                        Stm32H7Providers.Dma,
                        Stm32H7Providers.BuildDmaRoute(
                            rxStream, $"DMA_REQUEST_{Instance.Name}_RX", rxReq, RxDmaPriority, Nvic.RxDma),
                        [
                            new ResourceKey("dma-stream", $"{rxStream.Controller.Name}.S{rxStream.Number}"),
                            new ResourceKey("irq", $"IRQ:{rxStream.InterruptNumber}")
                        ]);
                }

                if (TxDma is { } txStream)
                {
                    int txReq = Instance.HasDmaRequests ? Instance.TxDmaRequestNumber : 0;
                    yield return new ResourceUse(
                        Stm32H7Providers.Dma,
                        Stm32H7Providers.BuildDmaRoute(
                            txStream, $"DMA_REQUEST_{Instance.Name}_TX", txReq, TxDmaPriority, Nvic.TxDma),
                        [
                            new ResourceKey("dma-stream", $"{txStream.Controller.Name}.S{txStream.Number}"),
                            new ResourceKey("irq", $"IRQ:{txStream.InterruptNumber}")
                        ]);
                }
            }
        }
    }

    public override CValue HwConfig => new CStruct(
        Driver.ConfigType,
        [
            new CField("instance", new CIdent(Instance.InstanceMacro + "_BASE", HalHeader, Instance.RegisterBase, CIntKind.UIntPtr)),
            new CField("instance_number", new CInt(Instance.InstanceNumber, CIntKind.U32)),
            new CField("register_base", new CInt(Instance.RegisterBase, CIntKind.Hex32)),
            new CField("hal_periph_clk", new CIdent(Instance.PeriphClkMacro, HalHeader, Instance.PeriphClkVal, CIntKind.U64)),
            new CField("sck_pin", BuildSpiPinEntry(Sck, Instance.Name + "_SCK")),
            new CField("miso_pin", BuildSpiPinEntry(Miso, Instance.Name + "_MISO")),
            new CField("mosi_pin", BuildSpiPinEntry(Mosi, Instance.Name + "_MOSI")),
            new CField("irqn", new CIdent(Instance.Name + "_IRQn", HalHeader, unchecked((ulong)(long)Instance.InterruptNumber), CIntKind.I32)),
            new CField("irq_priority", new CInt(Nvic.Spi, CIntKind.U8)),
            new CField("rx_dma", Transport == TransportMode.Dma && RxDma is { } rx && Instance.HasDmaRequests
                ? Stm32H7Providers.BuildDmaRoute(rx, $"DMA_REQUEST_{Instance.Name}_RX", Instance.RxDmaRequestNumber, RxDmaPriority, Nvic.RxDma)
                : CNull.Value),
            new CField("tx_dma", Transport == TransportMode.Dma && TxDma is { } tx && Instance.HasDmaRequests
                ? Stm32H7Providers.BuildDmaRoute(tx, $"DMA_REQUEST_{Instance.Name}_TX", Instance.TxDmaRequestNumber, TxDmaPriority, Nvic.TxDma)
                : CNull.Value)
        ]);

    public override ResourceUse BuildCsPinResource(IPin csPin, bool activeLow, SourceRef ownerSource)
    {
        if (csPin is not ChipPin cp || !ReferenceEquals(cp.Part, Part))
        {
            throw new InvalidDataException(
                $"{ownerSource.File}:{ownerSource.Member} OSCFG_PIN_CONFLICT: CS pin '{csPin.Name}' does not belong to {Part.Part}.");
        }

        int pullKind = activeLow ? 1 : 2;
        var pinCfg = new CStruct(
            Stm32H7Providers.Gpio.ConfigType,
            [
                new CField("entries", new CArray(Stm32H7Providers.PinEntryType,
                [
                    Stm32H7Providers.BuildPinEntry(
                        cp,
                        alternate: 0u,
                        alternateFunction: false,
                        openDrain: false,
                        pullKind: pullKind,
                        speedKind: (int)PinSpeed)
                ])),
                new CField("entry_count", new CInt(1, CIntKind.U32))
            ]);

        return new ResourceUse(
            Stm32H7Providers.Gpio,
            pinCfg,
            [new ResourceKey("pin", cp.GpioName)]);
    }

    public override uint GetCsPinHandle(IPin csPin, bool activeLow, SourceRef ownerSource)
    {
        if (csPin is not ChipPin cp || !ReferenceEquals(cp.Part, Part))
        {
            throw new InvalidDataException(
                $"{ownerSource.File}:{ownerSource.Member} OSCFG_PIN_CONFLICT: CS pin '{csPin.Name}' does not belong to {Part.Part}.");
        }

        return ((cp.PortIndex & 0xFFu) << 8) |
               (cp.Line & 0xFFu) |
               (activeLow ? 0u : 0x10000u);
    }

    public override void ValidateCsPin(IPin csPin, SourceRef ownerSource, ValidationContext ctx)
    {
        ArgumentNullException.ThrowIfNull(csPin);
        ArgumentNullException.ThrowIfNull(ctx);

        if (csPin is not ChipPin cp || !ReferenceEquals(cp.Part, Part))
        {
            ctx.Error(ownerSource, "OSCFG_PIN_CONFLICT",
                $"CS pin '{csPin.Name}' does not belong to chip '{Part.Part}' of SPI bus '{Name}'.");
        }
    }

    public override void Validate(ValidationContext ctx)
    {
        base.Validate(ctx);

        if (!ReferenceEquals(Instance.Part, Part))
        {
            ctx.Error(Source, "OSCFG_TOPOLOGY",
                $"SPI peripheral '{Instance.Name}' belongs to '{Instance.Part.Part}', expected '{Part.Part}'.");
        }

        if (Sck.GpioName == Miso.GpioName || Sck.GpioName == Mosi.GpioName || Miso.GpioName == Mosi.GpioName)
        {
            ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                $"SPI bus '{Name}' SCK, MISO, and MOSI must use distinct GPIO lines.");
        }

        foreach (var (pin, sig) in new[]
        {
            (Sck, Instance.Name + "_SCK"),
            (Miso, Instance.Name + "_MISO"),
            (Mosi, Instance.Name + "_MOSI")
        })
        {
            if (!ReferenceEquals(pin.Part, Part))
            {
                ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                    $"Pin '{pin.Name}' belongs to '{pin.Part.Part}', expected '{Part.Part}'.");
                continue;
            }

            if (!pin.Signals.Contains(sig))
            {
                ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                    $"Pin '{pin.Name}' does not support signal '{sig}' on {Part.Part} ({Part.Package}).");
                continue;
            }

            try
            {
                _ = pin.AlternateFunction(sig);
            }
            catch (InvalidDataException ex)
            {
                ctx.Error(Source, "OSCFG_PIN_CONFLICT", Stm32H7ClockPlanAdapter.StripOscfgPrefix(ex.Message));
            }
        }

        if (!Enum.IsDefined(PinPull) || !Enum.IsDefined(PinSpeed))
        {
            ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                $"SPI bus '{Name}' has an invalid GPIO electrical configuration.");
        }

        if (!Enum.IsDefined(RxDmaPriority) || !Enum.IsDefined(TxDmaPriority))
        {
            ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                $"SPI bus '{Name}' has an invalid DMA priority.");
        }

        CheckNvicPriority(ctx, Nvic.Spi, $"{Instance.Name} IRQ");

        if (Transport == TransportMode.Dma)
        {
            if (!Instance.HasDmaRequests)
            {
                ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                    $"SPI peripheral '{Instance.Name}' on {Part.Part} does not support DMA1/DMA2 requests.");
            }

            if (RxDma is null || TxDma is null)
            {
                ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                    $"SPI bus '{Name}' uses TransportMode.Dma and requires both rxDma and txDma streams.");
            }
            else
            {
                if (!ReferenceEquals(RxDma.Controller.Part, Part) || !ReferenceEquals(TxDma.Controller.Part, Part))
                {
                    ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                        $"SPI bus '{Name}' DMA streams must belong to '{Part.Part}'.");
                }
                else if ((RxDma.Controller != Part.DMA1 && RxDma.Controller != Part.DMA2) ||
                         (TxDma.Controller != Part.DMA1 && TxDma.Controller != Part.DMA2))
                {
                    ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                        $"SPI bus '{Name}' DMA streams must belong to DMA1 or DMA2.");
                }

                if (RxDma == TxDma)
                {
                    ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                        $"SPI bus '{Name}' RX and TX must use distinct DMA streams.");
                }

                CheckNvicPriority(ctx, Nvic.RxDma, $"{Instance.Name} RX DMA IRQ");
                CheckNvicPriority(ctx, Nvic.TxDma, $"{Instance.Name} TX DMA IRQ");
            }
        }

        if (ClockPlan.HasZeroDivider())
        {
            ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                $"SPI bus '{Name}' cannot compute kernel frequency because the clock plan contains a zero divider.");
        }
        else
        {
            try
            {
                ClockPlan.Plan.Validate();
                uint kernelHz = ClockPlan.Plan.SpiKernelHz(Instance);
                uint maxKernelHz = Instance.Name is "SPI1" or "SPI2" or "SPI3" ? 250_000_000u : 125_000_000u;
                if (kernelHz == 0u || kernelHz > maxKernelHz)
                {
                    ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                        $"SPI bus '{Name}' ({Instance.Name}) kernel frequency {kernelHz} Hz exceeds DS13313 limit ({maxKernelHz} Hz).");
                }
                else if (MaxHz > 0u)
                {
                    uint minSckHz = (kernelHz + 255u) / 256u;
                    if (MaxHz < minSckHz)
                    {
                        ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                            $"SPI bus '{Name}' MaxHz ({MaxHz} Hz) is below minimum reachable SCK ({minSckHz} Hz) at kernel clock {kernelHz} Hz (/256 prescaler).");
                    }
                }
            }
            catch (InvalidDataException ex)
            {
                ctx.Error(Source, "OSCFG_CLOCK_CONFLICT", Stm32H7ClockPlanAdapter.StripOscfgPrefix(ex.Message));
            }
        }
    }

    private void CheckNvicPriority(ValidationContext ctx, byte prio, string label)
    {
        if (prio is < 8 or > 15)
        {
            ctx.Error(Source, "OSCFG_IRQ_CONFLICT",
                $"SPI bus '{Name}' {label} NVIC priority ({prio}) must be within kernel-safe range 8..15.");
        }
    }

    private CStruct BuildSpiPinEntry(ChipPin pin, string signal)
    {
        uint af = 0u;
        try
        {
            af = pin.AlternateFunction(signal);
        }
        catch (InvalidDataException)
        {
        }

        return Stm32H7Providers.BuildPinEntry(
            pin,
            alternate: af,
            alternateFunction: true,
            openDrain: false,
            pullKind: (int)PinPull,
            speedKind: (int)PinSpeed);
    }
}

public static class Stm32H7Spi
{
    public static Stm32H7SpiNode Create(
        string name,
        PartSelection part,
        Stm32H7ClockPlanAdapter clockPlan,
        SPIPeripheral instance,
        ChipPin sck,
        ChipPin miso,
        ChipPin mosi,
        uint maxHz = 20_000_000,
        TransportMode transport = TransportMode.Irq,
        ChipDmaStream? rxDma = null,
        ChipDmaStream? txDma = null,
        uint maxSessions = 8,
        SpiPinPull pinPull = SpiPinPull.None,
        SpiPinSpeed pinSpeed = SpiPinSpeed.VeryHigh,
        Stm32H7DmaPriority rxDmaPriority = Stm32H7DmaPriority.Medium,
        Stm32H7DmaPriority txDmaPriority = Stm32H7DmaPriority.Medium,
        SpiNvic? nvic = null,
        SourceRef? source = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "") =>
        new(
            name,
            part,
            clockPlan,
            instance,
            sck,
            miso,
            mosi,
            maxHz,
            transport,
            rxDma,
            txDma,
            maxSessions,
            pinPull,
            pinSpeed,
            rxDmaPriority,
            txDmaPriority,
            nvic,
            source,
            callerFile,
            callerMember);

    public static DriverSupport Support(
        uint maxDevices = 1,
        TransportMode transport = TransportMode.Irq,
        [CallerFilePath] string file = "",
        [CallerMemberName] string member = "") =>
        SpiFamily.Support(Stm32H7SpiNode.DriverRef, maxDevices, transport, file, member);
}
