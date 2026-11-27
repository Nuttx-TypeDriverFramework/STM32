using System.Collections.Frozen;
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

    private sealed record SpiHwRoute(
        uint InstanceNumber,
        uint RegisterBase,
        int Irqn,
        int? RxDmaReq,
        int? TxDmaReq,
        string BusGroupMacro,
        ulong BusGroupVal,
        string BusPeriphMacro,
        ulong BusPeriphVal,
        string PeriphClkMacro,
        ulong PeriphClkVal);

    private static readonly FrozenDictionary<string, SpiHwRoute> SpiRoutes =
        new KeyValuePair<string, SpiHwRoute>[]
        {
            new("SPI1", new(1u, 0x40013000u, 35, 37, 38,
                "STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_SPI1", 4096UL, "RCC_PERIPHCLK_SPI1", 4096UL)),
            new("SPI2", new(2u, 0x40003800u, 36, 39, 40,
                "STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_SPI2", 16384UL, "RCC_PERIPHCLK_SPI2", 4096UL)),
            new("SPI3", new(3u, 0x40003C00u, 51, 61, 62,
                "STM32H7_LL_BUS_APB1_GRP1", 5UL, "LL_APB1_GRP1_PERIPH_SPI3", 32768UL, "RCC_PERIPHCLK_SPI3", 4096UL)),
            new("SPI4", new(4u, 0x40013400u, 84, 83, 84,
                "STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_SPI4", 8192UL, "RCC_PERIPHCLK_SPI4", 8192UL)),
            new("SPI5", new(5u, 0x40015000u, 85, 85, 86,
                "STM32H7_LL_BUS_APB2_GRP1", 7UL, "LL_APB2_GRP1_PERIPH_SPI5", 1048576UL, "RCC_PERIPHCLK_SPI5", 8192UL)),
            new("SPI6", new(6u, 0x58001400u, 86, null, null,
                "STM32H7_LL_BUS_APB4_GRP1", 9UL, "LL_APB4_GRP1_PERIPH_SPI6", 32UL, "RCC_PERIPHCLK_SPI6", 16384UL)),
        }.ToFrozenDictionary(StringComparer.Ordinal);

    // Non-default AF overrides on STM32H723 (DS13313 Table 11); all other bonded SPI1..6 signals use default per-instance AF.
    private static readonly FrozenDictionary<(string Pin, string Signal), uint> SpecialSpiAf =
        new KeyValuePair<(string Pin, string Signal), uint>[]
        {
            new(("PB4", "SPI2_NSS"), 7u),
            new(("PB2", "SPI3_MOSI"), 7u),
            new(("PB5", "SPI3_MOSI"), 7u),
            new(("PD6", "SPI3_MOSI"), 5u),
            new(("PA4", "SPI6_NSS"), 8u),
            new(("PA5", "SPI6_SCK"), 8u),
            new(("PA6", "SPI6_MISO"), 8u),
            new(("PA7", "SPI6_MOSI"), 8u),
            new(("PA15", "SPI6_NSS"), 7u),
            new(("PB3", "SPI6_SCK"), 8u),
            new(("PB4", "SPI6_MISO"), 8u),
            new(("PB5", "SPI6_MOSI"), 8u),
        }.ToFrozenDictionary();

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
        bool useDma = false,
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
            useDma,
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

    public override DriverRef Driver => DriverRef;

    public override IEnumerable<ResourceUse> Resources
    {
        get
        {
            var route = ResolveRoute(Instance.Name);
            var clockCfg = new CStruct(
                Stm32H7Providers.Rcc.ConfigType,
                [
                    new CField("bus_group", new CIdent(route.BusGroupMacro, VariantHeader, route.BusGroupVal, CIntKind.U32)),
                    new CField("ll_bus_periph", new CIdent(route.BusPeriphMacro, LlBusHeader, route.BusPeriphVal, CIntKind.U32)),
                    new CField("hal_periph_clk", new CIdent(route.PeriphClkMacro, HalHeader, route.PeriphClkVal, CIntKind.U64))
                ]);
            yield return new ResourceUse(Stm32H7Providers.Rcc, clockCfg, [new ResourceKey("clock", Instance.Name)]);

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
                    new ResourceKey("pin", Sck.Name),
                    new ResourceKey("pin", Miso.Name),
                    new ResourceKey("pin", Mosi.Name)
                ]);

            var irqCfg = new CStruct(
                Stm32H7Providers.Irq.ConfigType,
                [
                    new CField("irqn", new CIdent(Instance.Name + "_IRQn", HalHeader, unchecked((ulong)(long)route.Irqn), CIntKind.I32)),
                    new CField("priority", new CInt(Nvic.Spi, CIntKind.U8))
                ]);
            yield return new ResourceUse(
                Stm32H7Providers.Irq,
                irqCfg,
                [new ResourceKey("irq", $"IRQ:{route.Irqn}")]);

            if (UseDma)
            {
                if (RxDma is { } rxStream)
                {
                    int rxReq = route.RxDmaReq ?? 0;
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
                    int txReq = route.TxDmaReq ?? 0;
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

    public override CValue HwConfig
    {
        get
        {
            var route = ResolveRoute(Instance.Name);
            return new CStruct(
                Driver.ConfigType,
                [
                    new CField("instance", new CIdent(Instance.InstanceMacro + "_BASE", HalHeader, route.RegisterBase, CIntKind.UIntPtr)),
                    new CField("instance_number", new CInt(route.InstanceNumber, CIntKind.U32)),
                    new CField("register_base", new CInt(route.RegisterBase, CIntKind.Hex32)),
                    new CField("hal_periph_clk", new CIdent(route.PeriphClkMacro, HalHeader, route.PeriphClkVal, CIntKind.U64)),
                    new CField("sck_pin", BuildSpiPinEntry(Sck, Instance.Name + "_SCK")),
                    new CField("miso_pin", BuildSpiPinEntry(Miso, Instance.Name + "_MISO")),
                    new CField("mosi_pin", BuildSpiPinEntry(Mosi, Instance.Name + "_MOSI")),
                    new CField("irqn", new CIdent(Instance.Name + "_IRQn", HalHeader, unchecked((ulong)(long)route.Irqn), CIntKind.I32)),
                    new CField("irq_priority", new CInt(Nvic.Spi, CIntKind.U8)),
                    new CField("rx_dma", UseDma && RxDma is { } rx && route.RxDmaReq is { } rxReq
                        ? Stm32H7Providers.BuildDmaRoute(rx, $"DMA_REQUEST_{Instance.Name}_RX", rxReq, RxDmaPriority, Nvic.RxDma)
                        : CNull.Value),
                    new CField("tx_dma", UseDma && TxDma is { } tx && route.TxDmaReq is { } txReq
                        ? Stm32H7Providers.BuildDmaRoute(tx, $"DMA_REQUEST_{Instance.Name}_TX", txReq, TxDmaPriority, Nvic.TxDma)
                        : CNull.Value)
                ]);
        }
    }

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
            [new ResourceKey("pin", cp.Name)]);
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
            }
        }

        CheckNvicPriority(ctx, Nvic.Spi, $"{Instance.Name} IRQ");

        if (UseDma)
        {
            var route = ResolveRoute(Instance.Name);
            if (route.RxDmaReq is null || route.TxDmaReq is null)
            {
                ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                    $"SPI peripheral '{Instance.Name}' on {Part.Part} does not support DMA1/DMA2 requests.");
            }

            if (RxDma is null || TxDma is null)
            {
                ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                    $"SPI bus '{Name}' has useDma=true and requires both rxDma and txDma streams.");
            }
            else
            {
                if (!ReferenceEquals(RxDma.Controller.Part, Part) || !ReferenceEquals(TxDma.Controller.Part, Part))
                {
                    ctx.Error(Source, "OSCFG_DMA_EXHAUSTED",
                        $"SPI bus '{Name}' DMA streams must belong to '{Part.Part}'.");
                }
                CheckNvicPriority(ctx, Nvic.RxDma, $"{Instance.Name} RX DMA IRQ");
                CheckNvicPriority(ctx, Nvic.TxDma, $"{Instance.Name} TX DMA IRQ");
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
        uint af = ResolveSpiAf(pin, Instance.Name, signal);
        return Stm32H7Providers.BuildPinEntry(
            pin,
            alternate: af,
            alternateFunction: true,
            openDrain: false,
            pullKind: (int)PinPull,
            speedKind: (int)PinSpeed);
    }

    private static uint ResolveSpiAf(ChipPin pin, string instanceName, string signal)
    {
        if (SpecialSpiAf.TryGetValue((pin.GpioName, signal), out uint special))
            return special;

        return instanceName switch
        {
            "SPI3" => 6u,
            _ => 5u
        };
    }

    private static SpiHwRoute ResolveRoute(string instanceName) =>
        SpiRoutes.TryGetValue(instanceName, out var route)
            ? route
            : throw new InvalidDataException($"OSCFG_TOPOLOGY: Unsupported STM32H7 SPI instance '{instanceName}'.");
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
        bool useDma = false,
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
            useDma,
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
        bool useDma = false,
        [CallerFilePath] string file = "",
        [CallerMemberName] string member = "") =>
        SpiFamily.Support(Stm32H7SpiNode.DriverRef, maxDevices, useDma, file, member);
}
