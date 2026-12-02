using System.Runtime.CompilerServices;
using CSConfig.Hardware;
using CSConfig.NuttX.Families;

namespace ST.STM32.STM32H7.Host;

public enum SdmmcPinPull { None = 0, Up = 1, Down = 2 }
public enum SdmmcPinSpeed { Low = 0, Medium = 1, High = 2, VeryHigh = 3 }

public sealed class Stm32H7SdmmcNode : SdmmcSlotNodeBase
{
    public const uint MaxSdmmcKernelHz = 200_000_000u;
    public const uint IdentCeilingHz = 400_000u;
    public const uint MaxClkDiv = 0x3FFu;

    private const string VariantHeader = Stm32H7Providers.VariantHeader;
    private const string SdmmcHeader = "<arch/chip/stm32h7_sdmmc.h>";
    private const string HalHeader = Stm32H7Providers.HalHeader;
    private const string LlBusHeader = Stm32H7Providers.LlBusHeader;

    private readonly string? bounceMemoryDomain;

    private static readonly CStruct SdmmcDriverConfigSchema = new(
        new CType("stm32h7_sdmmc_driver_config_t", SdmmcHeader),
        [
            new CField("instance", new CIdent("SDMMC2_BASE", HalHeader, 0x48022400UL, CIntKind.UIntPtr)),
            new CField("instance_number", new CInt(2, CIntKind.U32)),
            new CField("register_base", new CInt(0x48022400UL, CIntKind.Hex32)),
            new CField("hal_periph_clk", new CIdent("RCC_PERIPHCLK_SDMMC", HalHeader, 0x00010000UL, CIntKind.U64)),
            new CField("idma_master_id", new CInt(PartSelection.Sdmmc2IdmaMasterId, CIntKind.U8)),
            new CField("bus_width", MapBusWidth(SdmmcBusWidth.Width4Bit)),
            new CField("media_policy", MapMediaPolicy(SdmmcMediaPolicy.SdOnly)),
            new CField("irq_priority", new CInt(8, CIntKind.U8)),
            new CField("irqn", new CInt(124, CIntKind.I32)),
            new CField("removable", new CBool(true)),
            new CField("cd_active_low", new CBool(true)),
            new CField("wp_active_low", new CBool(false)),
            new CField("ck_pin", Stm32H7Providers.PinEntrySchema),
            new CField("cmd_pin", Stm32H7Providers.PinEntrySchema),
            new CField("d0_pin", Stm32H7Providers.PinEntrySchema),
            new CField("d1_pin", Stm32H7Providers.PinEntrySchema),
            new CField("d2_pin", Stm32H7Providers.PinEntrySchema),
            new CField("d3_pin", Stm32H7Providers.PinEntrySchema),
            new CField("d4_pin", Stm32H7Providers.PinEntrySchema),
            new CField("d5_pin", Stm32H7Providers.PinEntrySchema),
            new CField("d6_pin", Stm32H7Providers.PinEntrySchema),
            new CField("d7_pin", Stm32H7Providers.PinEntrySchema),
            new CField("cd_pin", Stm32H7Providers.PinEntrySchema),
            new CField("wp_pin", Stm32H7Providers.PinEntrySchema)
        ]);

    public static DriverRef DriverRef { get; } = new(
        Symbol: "stm32h7_sdmmc_driver",
        Compatible: "st,stm32h7-sdmmc",
        Header: SdmmcHeader,
        ConfigSymbol: "STM32H7_SDMMC",
        Family: BlockFamily.Ref,
        ConfigSchema: SdmmcDriverConfigSchema,
        SupportsPoll: true,
        SupportsIrq: true,
        SupportsDma: true,
        SupportedMasterMask: (1UL << (int)PartSelection.Sdmmc1IdmaMasterId) | (1UL << (int)PartSelection.Sdmmc2IdmaMasterId));

    public PartSelection Part { get; }
    public Stm32H7ClockPlanAdapter Clock { get; }
    public SDMMCPeripheral Instance { get; }
    public ChipPin Ck { get; }
    public ChipPin Cmd { get; }
    public ChipPin D0 { get; }
    public ChipPin? D1 { get; }
    public ChipPin? D2 { get; }
    public ChipPin? D3 { get; }
    public ChipPin? D4 { get; }
    public ChipPin? D5 { get; }
    public ChipPin? D6 { get; }
    public ChipPin? D7 { get; }
    public ChipPin? Cd { get; }
    public bool CdActiveLow { get; }
    public ChipPin? Wp { get; }
    public bool WpActiveLow { get; }
    public SdmmcPinPull BusPull { get; }
    public SdmmcPinSpeed PinSpeed { get; }
    public byte IrqPriority { get; }

    public Stm32H7SdmmcNode(
        string name,
        PartSelection part,
        Stm32H7ClockPlanAdapter clockPlan,
        SDMMCPeripheral instance,
        ChipPin ck,
        ChipPin cmd,
        ChipPin d0,
        ChipPin? d1 = null,
        ChipPin? d2 = null,
        ChipPin? d3 = null,
        ChipPin? d4 = null,
        ChipPin? d5 = null,
        ChipPin? d6 = null,
        ChipPin? d7 = null,
        uint maxHz = MaxSd3v3HighSpeedHz,
        SdmmcBusWidth busWidth = SdmmcBusWidth.Width4Bit,
        SdmmcMediaPolicy media = SdmmcMediaPolicy.Auto,
        bool removable = true,
        ChipPin? cd = null,
        bool cdActiveLow = true,
        ChipPin? wp = null,
        bool wpActiveLow = false,
        TransportMode transport = TransportMode.Dma,
        uint? bounceSectors = null,
        string? bounceMemoryDomain = null,
        string? vfsPath = null,
        SdmmcPinPull busPull = SdmmcPinPull.Up,
        SdmmcPinSpeed pinSpeed = SdmmcPinSpeed.VeryHigh,
        byte irqPriority = 8,
        SourceRef? source = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "")
        : base(
            name,
            maxHz,
            busWidth,
            media,
            removable,
            supports1v8Signaling: false,
            transport,
            bounceSectors,
            vfsPath,
            source,
            callerFile,
            callerMember)
    {
        ArgumentNullException.ThrowIfNull(part);
        ArgumentNullException.ThrowIfNull(clockPlan);
        ArgumentNullException.ThrowIfNull(instance);
        ArgumentNullException.ThrowIfNull(ck);
        ArgumentNullException.ThrowIfNull(cmd);
        ArgumentNullException.ThrowIfNull(d0);

        Part = part;
        Clock = clockPlan;
        Instance = instance;
        Ck = ck;
        Cmd = cmd;
        D0 = d0;
        D1 = d1;
        D2 = d2;
        D3 = d3;
        D4 = d4;
        D5 = d5;
        D6 = d6;
        D7 = d7;
        Cd = cd;
        CdActiveLow = cdActiveLow;
        Wp = wp;
        WpActiveLow = wpActiveLow;
        BusPull = busPull;
        PinSpeed = pinSpeed;
        IrqPriority = irqPriority;
        this.bounceMemoryDomain = bounceMemoryDomain;
    }

    protected override IChip Chip => Part;
    protected override string? BounceMemoryDomain => bounceMemoryDomain;
    protected override uint? IdmaMasterId => Instance.IdmaMasterId > 0u ? Instance.IdmaMasterId : null;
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

            var entries = new List<CValue>(12)
            {
                BuildCkPinEntry(),
                BuildBusPinEntry(Cmd, Instance.Name + "_CMD"),
                BuildBusPinEntry(D0, Instance.Name + "_D0")
            };
            var pinKeys = new List<ResourceKey>(12)
            {
                new("pin", Ck.GpioName),
                new("pin", Cmd.GpioName),
                new("pin", D0.GpioName)
            };

            void AddBusPin(ChipPin? pin, string suffix)
            {
                if (pin is null)
                    return;
                entries.Add(BuildBusPinEntry(pin, Instance.Name + suffix));
                pinKeys.Add(new ResourceKey("pin", pin.GpioName));
            }

            if (BusWidth is SdmmcBusWidth.Width4Bit or SdmmcBusWidth.Width8Bit)
            {
                AddBusPin(D1, "_D1");
                AddBusPin(D2, "_D2");
                AddBusPin(D3, "_D3");
            }

            if (BusWidth == SdmmcBusWidth.Width8Bit)
            {
                AddBusPin(D4, "_D4");
                AddBusPin(D5, "_D5");
                AddBusPin(D6, "_D6");
                AddBusPin(D7, "_D7");
            }

            if (Cd is { } cdPin)
            {
                entries.Add(BuildDetectPinEntry(cdPin, CdActiveLow));
                pinKeys.Add(new ResourceKey("pin", cdPin.GpioName));
            }

            if (Wp is { } wpPin)
            {
                entries.Add(BuildDetectPinEntry(wpPin, WpActiveLow));
                pinKeys.Add(new ResourceKey("pin", wpPin.GpioName));
            }

            var pinCfg = new CStruct(
                Stm32H7Providers.Gpio.ConfigType,
                [
                    new CField("entries", new CArray(Stm32H7Providers.PinEntryType, entries)),
                    new CField("entry_count", new CInt((ulong)entries.Count, CIntKind.U32))
                ]);
            yield return new ResourceUse(Stm32H7Providers.Gpio, pinCfg, pinKeys);

            if (Transport != TransportMode.Poll)
            {
                var irqCfg = new CStruct(
                    Stm32H7Providers.Irq.ConfigType,
                    [
                        new CField("irqn", new CIdent(Instance.Name + "_IRQn", HalHeader, unchecked((ulong)(long)Instance.InterruptNumber), CIntKind.I32)),
                        new CField("priority", new CInt(IrqPriority, CIntKind.U8))
                    ]);
                yield return new ResourceUse(
                    Stm32H7Providers.Irq,
                    irqCfg,
                    [new ResourceKey("irq", $"IRQ:{Instance.InterruptNumber}")]);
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
            new CField("idma_master_id", new CInt(Instance.IdmaMasterId, CIntKind.U8)),
            new CField("bus_width", MapBusWidth(BusWidth)),
            new CField("media_policy", MapMediaPolicy(Media)),
            new CField("irq_priority", new CInt(IrqPriority, CIntKind.U8)),
            new CField("irqn", new CIdent(Instance.Name + "_IRQn", HalHeader, unchecked((ulong)(long)Instance.InterruptNumber), CIntKind.I32)),
            new CField("removable", new CBool(Removable)),
            new CField("cd_active_low", new CBool(CdActiveLow)),
            new CField("wp_active_low", new CBool(WpActiveLow)),
            new CField("ck_pin", BuildCkPinEntry()),
            new CField("cmd_pin", BuildBusPinEntry(Cmd, Instance.Name + "_CMD")),
            new CField("d0_pin", BuildBusPinEntry(D0, Instance.Name + "_D0")),
            new CField("d1_pin", BusWidth is SdmmcBusWidth.Width4Bit or SdmmcBusWidth.Width8Bit && D1 is { } d1
                ? BuildBusPinEntry(d1, Instance.Name + "_D1") : CNull.Value),
            new CField("d2_pin", BusWidth is SdmmcBusWidth.Width4Bit or SdmmcBusWidth.Width8Bit && D2 is { } d2
                ? BuildBusPinEntry(d2, Instance.Name + "_D2") : CNull.Value),
            new CField("d3_pin", BusWidth is SdmmcBusWidth.Width4Bit or SdmmcBusWidth.Width8Bit && D3 is { } d3
                ? BuildBusPinEntry(d3, Instance.Name + "_D3") : CNull.Value),
            new CField("d4_pin", BusWidth == SdmmcBusWidth.Width8Bit && D4 is { } d4
                ? BuildBusPinEntry(d4, Instance.Name + "_D4") : CNull.Value),
            new CField("d5_pin", BusWidth == SdmmcBusWidth.Width8Bit && D5 is { } d5
                ? BuildBusPinEntry(d5, Instance.Name + "_D5") : CNull.Value),
            new CField("d6_pin", BusWidth == SdmmcBusWidth.Width8Bit && D6 is { } d6
                ? BuildBusPinEntry(d6, Instance.Name + "_D6") : CNull.Value),
            new CField("d7_pin", BusWidth == SdmmcBusWidth.Width8Bit && D7 is { } d7
                ? BuildBusPinEntry(d7, Instance.Name + "_D7") : CNull.Value),
            new CField("cd_pin", Cd is { } cdPin ? BuildDetectPinEntry(cdPin, CdActiveLow) : CNull.Value),
            new CField("wp_pin", Wp is { } wpPin ? BuildDetectPinEntry(wpPin, WpActiveLow) : CNull.Value)
        ]);

    public override void Validate(ValidationContext ctx)
    {
        base.Validate(ctx);

        if (!ReferenceEquals(Instance.Part, Part))
        {
            ctx.Error(Source, "OSCFG_TOPOLOGY",
                $"SDMMC peripheral '{Instance.Name}' belongs to '{Instance.Part.Part}', expected '{Part.Part}'.");
        }

        if (Instance.RegisterBase == 0u || Instance.IdmaMasterId == 0u)
        {
            ctx.Error(Source, "OSCFG_TOPOLOGY",
                $"SDMMC peripheral '{Instance.Name}' is not routable on '{Part.Part}'.");
        }

        switch (BusWidth)
        {
            case SdmmcBusWidth.Width1Bit:
                if (D1 is not null || D2 is not null || D3 is not null ||
                    D4 is not null || D5 is not null || D6 is not null || D7 is not null)
                {
                    ctx.Error(Source, "OSCFG_TOPOLOGY",
                        $"SDMMC slot '{Name}' is configured as 1-bit and must not specify D1..D7 pins.");
                }
                break;

            case SdmmcBusWidth.Width4Bit:
                if (D1 is null || D2 is null || D3 is null)
                {
                    ctx.Error(Source, "OSCFG_TOPOLOGY",
                        $"SDMMC slot '{Name}' is configured as 4-bit and requires D1, D2, and D3 pins.");
                }
                if (D4 is not null || D5 is not null || D6 is not null || D7 is not null)
                {
                    ctx.Error(Source, "OSCFG_TOPOLOGY",
                        $"SDMMC slot '{Name}' is configured as 4-bit and must not specify D4..D7 pins.");
                }
                break;

            case SdmmcBusWidth.Width8Bit:
                if (D1 is null || D2 is null || D3 is null ||
                    D4 is null || D5 is null || D6 is null || D7 is null)
                {
                    ctx.Error(Source, "OSCFG_TOPOLOGY",
                        $"SDMMC slot '{Name}' is configured as 8-bit and requires all D0..D7 pins.");
                }
                break;
        }

        var seenGpioLines = new HashSet<string>(StringComparer.Ordinal);
        void CheckDistinctAndPart(ChipPin pin, string role)
        {
            if (!ReferenceEquals(pin.Part, Part))
            {
                ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                    $"Pin '{pin.Name}' ({role}) belongs to '{pin.Part.Part}', expected '{Part.Part}'.");
            }
            if (!seenGpioLines.Add(pin.GpioName))
            {
                ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                    $"SDMMC slot '{Name}' reuses GPIO line '{pin.GpioName}' across multiple signals ({role}).");
            }
        }

        void ValidateAfBusPin(ChipPin? pin, string suffix)
        {
            if (pin is null)
                return;

            string sig = Instance.Name + suffix;
            CheckDistinctAndPart(pin, sig);

            if (pin.IsAnalogSwitchPad)
            {
                ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                    $"SDMMC slot '{Name}' high-speed signal '{sig}' cannot use analog-switch pad '{pin.Name}'; use direct digital pad '{pin.GpioName}'.");
                return;
            }

            if (!ReferenceEquals(pin.Part, Part))
                return;

            if (!pin.Signals.Contains(sig))
            {
                ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                    $"Pin '{pin.Name}' does not support signal '{sig}' on {Part.Part} ({Part.Package}).");
                return;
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

        ValidateAfBusPin(Ck, "_CK");
        ValidateAfBusPin(Cmd, "_CMD");
        ValidateAfBusPin(D0, "_D0");
        if (BusWidth is SdmmcBusWidth.Width4Bit or SdmmcBusWidth.Width8Bit)
        {
            ValidateAfBusPin(D1, "_D1");
            ValidateAfBusPin(D2, "_D2");
            ValidateAfBusPin(D3, "_D3");
        }
        if (BusWidth == SdmmcBusWidth.Width8Bit)
        {
            ValidateAfBusPin(D4, "_D4");
            ValidateAfBusPin(D5, "_D5");
            ValidateAfBusPin(D6, "_D6");
            ValidateAfBusPin(D7, "_D7");
        }

        if (Cd is { } cdPin)
        {
            CheckDistinctAndPart(cdPin, "CD");
            if (cdPin.IsAnalogSwitchPad)
            {
                ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                    $"SDMMC slot '{Name}' card-detect pin cannot use analog-switch pad '{cdPin.Name}'; use '{cdPin.GpioName}'.");
            }
        }

        if (Wp is { } wpPin)
        {
            CheckDistinctAndPart(wpPin, "WP");
            if (wpPin.IsAnalogSwitchPad)
            {
                ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                    $"SDMMC slot '{Name}' write-protect pin cannot use analog-switch pad '{wpPin.Name}'; use '{wpPin.GpioName}'.");
            }
        }

        if (!Enum.IsDefined(BusPull) || !Enum.IsDefined(PinSpeed))
        {
            ctx.Error(Source, "OSCFG_PIN_CONFLICT",
                $"SDMMC slot '{Name}' has an invalid GPIO electrical configuration.");
        }

        if (IrqPriority is < 8 or > 15)
        {
            ctx.Error(Source, "OSCFG_IRQ_CONFLICT",
                $"SDMMC slot '{Name}' ({Instance.Name}) NVIC priority ({IrqPriority}) must be within kernel-safe range 8..15.");
        }

        if (Clock.HasZeroDivider())
        {
            ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                $"SDMMC slot '{Name}' cannot compute kernel frequency because the clock plan contains a zero divider.");
        }
        else
        {
            try
            {
                Clock.Plan.Validate();
                uint kernelHz = Clock.Plan.SdmmcKernelHz(Instance);
                if (kernelHz == 0u)
                {
                    ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                        $"SDMMC slot '{Name}' ({Instance.Name}) kernel clock is 0 Hz; configure ClockPlan.SdmmcSource = SdmmcClockSource.Pll1Q or Pll2R.");
                }
                else if (kernelHz > MaxSdmmcKernelHz)
                {
                    ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                        $"SDMMC slot '{Name}' ({Instance.Name}) kernel clock ({kernelHz} Hz) exceeds DS13313 limit ({MaxSdmmcKernelHz} Hz).");
                }
                else
                {
                    uint minDividedHz = (uint)(((ulong)kernelHz + (2UL * MaxClkDiv) - 1UL) / (2UL * MaxClkDiv));
                    if (minDividedHz > IdentCeilingHz)
                    {
                        ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                            $"SDMMC slot '{Name}' ({Instance.Name}) kernel clock ({kernelHz} Hz) cannot divide down to <= {IdentCeilingHz} Hz identification clock (minimum reachable is {minDividedHz} Hz).");
                    }
                    else if (MaxHz > 0u && MaxHz < minDividedHz)
                    {
                        ctx.Error(Source, "OSCFG_CLOCK_CONFLICT",
                            $"SDMMC slot '{Name}' MaxHz ({MaxHz} Hz) is below minimum reachable SDMMC_CK ({minDividedHz} Hz) at kernel clock {kernelHz} Hz.");
                    }
                }
            }
            catch (InvalidDataException ex)
            {
                ctx.Error(Source, "OSCFG_CLOCK_CONFLICT", Stm32H7ClockPlanAdapter.StripOscfgPrefix(ex.Message));
            }
        }
    }

    private CStruct BuildCkPinEntry()
    {
        uint af = TryLookupAf(Ck, Instance.Name + "_CK");
        return Stm32H7Providers.BuildPinEntry(
            Ck,
            alternate: af,
            mode: Stm32H7GpioPinMode.AlternatePushPull,
            pullKind: (int)SdmmcPinPull.None,
            speedKind: (int)PinSpeed);
    }

    private CStruct BuildBusPinEntry(ChipPin pin, string signal)
    {
        uint af = TryLookupAf(pin, signal);
        return Stm32H7Providers.BuildPinEntry(
            pin,
            alternate: af,
            mode: Stm32H7GpioPinMode.AlternatePushPull,
            pullKind: (int)BusPull,
            speedKind: (int)PinSpeed);
    }

    private static CStruct BuildDetectPinEntry(ChipPin pin, bool activeLow) =>
        Stm32H7Providers.BuildPinEntry(
            pin,
            alternate: 0u,
            mode: Stm32H7GpioPinMode.Input,
            pullKind: activeLow ? (int)SdmmcPinPull.Up : (int)SdmmcPinPull.Down,
            speedKind: (int)SdmmcPinSpeed.Low);

    private static uint TryLookupAf(ChipPin pin, string signal)
    {
        try
        {
            return pin.AlternateFunction(signal);
        }
        catch (InvalidDataException)
        {
            return 0u;
        }
    }
}

public static class Stm32H7Sdmmc
{
    public static Stm32H7SdmmcNode Create1Bit(
        string name,
        PartSelection part,
        Stm32H7ClockPlanAdapter clockPlan,
        SDMMCPeripheral instance,
        ChipPin ck,
        ChipPin cmd,
        ChipPin d0,
        uint maxHz = SdmmcSlotNodeBase.MaxSd3v3HighSpeedHz,
        SdmmcMediaPolicy media = SdmmcMediaPolicy.Auto,
        bool removable = true,
        ChipPin? cd = null,
        bool cdActiveLow = true,
        ChipPin? wp = null,
        bool wpActiveLow = false,
        TransportMode transport = TransportMode.Dma,
        uint? bounceSectors = null,
        string? bounceMemoryDomain = null,
        string? vfsPath = null,
        SdmmcPinPull busPull = SdmmcPinPull.Up,
        SdmmcPinSpeed pinSpeed = SdmmcPinSpeed.VeryHigh,
        byte irqPriority = 8,
        SourceRef? source = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "") =>
        new(
            name: name,
            part: part,
            clockPlan: clockPlan,
            instance: instance,
            ck: ck,
            cmd: cmd,
            d0: d0,
            maxHz: maxHz,
            busWidth: SdmmcBusWidth.Width1Bit,
            media: media,
            removable: removable,
            cd: cd,
            cdActiveLow: cdActiveLow,
            wp: wp,
            wpActiveLow: wpActiveLow,
            transport: transport,
            bounceSectors: bounceSectors,
            bounceMemoryDomain: bounceMemoryDomain,
            vfsPath: vfsPath,
            busPull: busPull,
            pinSpeed: pinSpeed,
            irqPriority: irqPriority,
            source: source,
            callerFile: callerFile,
            callerMember: callerMember);

    public static Stm32H7SdmmcNode Create4Bit(
        string name,
        PartSelection part,
        Stm32H7ClockPlanAdapter clockPlan,
        SDMMCPeripheral instance,
        ChipPin ck,
        ChipPin cmd,
        ChipPin d0,
        ChipPin d1,
        ChipPin d2,
        ChipPin d3,
        uint maxHz = SdmmcSlotNodeBase.MaxSd3v3HighSpeedHz,
        SdmmcMediaPolicy media = SdmmcMediaPolicy.Auto,
        bool removable = true,
        ChipPin? cd = null,
        bool cdActiveLow = true,
        ChipPin? wp = null,
        bool wpActiveLow = false,
        TransportMode transport = TransportMode.Dma,
        uint? bounceSectors = null,
        string? bounceMemoryDomain = null,
        string? vfsPath = null,
        SdmmcPinPull busPull = SdmmcPinPull.Up,
        SdmmcPinSpeed pinSpeed = SdmmcPinSpeed.VeryHigh,
        byte irqPriority = 8,
        SourceRef? source = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "")
    {
        ArgumentNullException.ThrowIfNull(d1);
        ArgumentNullException.ThrowIfNull(d2);
        ArgumentNullException.ThrowIfNull(d3);

        return new(
            name: name,
            part: part,
            clockPlan: clockPlan,
            instance: instance,
            ck: ck,
            cmd: cmd,
            d0: d0,
            d1: d1,
            d2: d2,
            d3: d3,
            maxHz: maxHz,
            busWidth: SdmmcBusWidth.Width4Bit,
            media: media,
            removable: removable,
            cd: cd,
            cdActiveLow: cdActiveLow,
            wp: wp,
            wpActiveLow: wpActiveLow,
            transport: transport,
            bounceSectors: bounceSectors,
            bounceMemoryDomain: bounceMemoryDomain,
            vfsPath: vfsPath,
            busPull: busPull,
            pinSpeed: pinSpeed,
            irqPriority: irqPriority,
            source: source,
            callerFile: callerFile,
            callerMember: callerMember);
    }

    public static Stm32H7SdmmcNode Create8Bit(
        string name,
        PartSelection part,
        Stm32H7ClockPlanAdapter clockPlan,
        SDMMCPeripheral instance,
        ChipPin ck,
        ChipPin cmd,
        ChipPin d0,
        ChipPin d1,
        ChipPin d2,
        ChipPin d3,
        ChipPin d4,
        ChipPin d5,
        ChipPin d6,
        ChipPin d7,
        uint maxHz = SdmmcSlotNodeBase.MaxEmmc3v3HighSpeedHz,
        SdmmcMediaPolicy media = SdmmcMediaPolicy.EmmcOnly,
        bool removable = false,
        ChipPin? cd = null,
        bool cdActiveLow = true,
        ChipPin? wp = null,
        bool wpActiveLow = false,
        TransportMode transport = TransportMode.Dma,
        uint? bounceSectors = null,
        string? bounceMemoryDomain = null,
        string? vfsPath = null,
        SdmmcPinPull busPull = SdmmcPinPull.Up,
        SdmmcPinSpeed pinSpeed = SdmmcPinSpeed.VeryHigh,
        byte irqPriority = 8,
        SourceRef? source = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "")
    {
        ArgumentNullException.ThrowIfNull(d1);
        ArgumentNullException.ThrowIfNull(d2);
        ArgumentNullException.ThrowIfNull(d3);
        ArgumentNullException.ThrowIfNull(d4);
        ArgumentNullException.ThrowIfNull(d5);
        ArgumentNullException.ThrowIfNull(d6);
        ArgumentNullException.ThrowIfNull(d7);

        return new(
            name: name,
            part: part,
            clockPlan: clockPlan,
            instance: instance,
            ck: ck,
            cmd: cmd,
            d0: d0,
            d1: d1,
            d2: d2,
            d3: d3,
            d4: d4,
            d5: d5,
            d6: d6,
            d7: d7,
            maxHz: maxHz,
            busWidth: SdmmcBusWidth.Width8Bit,
            media: media,
            removable: removable,
            cd: cd,
            cdActiveLow: cdActiveLow,
            wp: wp,
            wpActiveLow: wpActiveLow,
            transport: transport,
            bounceSectors: bounceSectors,
            bounceMemoryDomain: bounceMemoryDomain,
            vfsPath: vfsPath,
            busPull: busPull,
            pinSpeed: pinSpeed,
            irqPriority: irqPriority,
            source: source,
            callerFile: callerFile,
            callerMember: callerMember);
    }

    public static DriverSupport Support(
        uint maxDevices = 1,
        TransportMode transport = TransportMode.Dma,
        uint? bounceSectors = null,
        [CallerFilePath] string file = "",
        [CallerMemberName] string member = "") =>
        SdmmcSlotNodeBase.Support(
            Stm32H7SdmmcNode.DriverRef,
            maxDevices,
            transport,
            bounceSectors,
            file,
            member);
}
