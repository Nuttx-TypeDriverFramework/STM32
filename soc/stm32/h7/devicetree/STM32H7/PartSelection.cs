using System.Collections.ObjectModel;
using System.Globalization;

namespace ST.STM32.STM32H7;

internal sealed record ChipPinData(string Name, int PhysicalPosition, string[] Signals);

public enum Pll1ClockSource { HseCrystal, Hsi }
public enum SystemClockSource { Pll1P, Hsi }
public enum UartClockSource { Pclk2, Hsi, Pclk1 }
public enum SdmmcClockSource { None = 0, Pll1Q = 1, Pll2R = 2 }
public enum UsbClockSource { None = 0, Pll3Q = 1, Hsi48 = 2, Pll1Q = 3 }
public enum FmcClockSource { D1Hclk = 0, Pll1Q = 1, Pll2R = 2, Clkp = 3 }
public enum OspiClockSource { D1Hclk = 0, Pll1Q = 1, Pll2R = 2, Clkp = 3 }
public enum I2c1235ClockSource { D2Pclk1 = 0, Pll3R = 1, Hsi = 2, Csi = 3 }
public enum I2c4ClockSource { D3Pclk1 = 0, Pll3R = 1, Hsi = 2, Csi = 3 }
public enum AdcClockSource { None = 0, Pll2P = 1, Pll3R = 2, Clkp = 3 }
public enum FdcanClockSource { None = 0, Hse = 1, Pll1Q = 2, Pll2Q = 3 }

public abstract class Stm32H7ClockPlan
{
    public abstract uint HseCrystalHz { get; init; }
    public abstract uint CpuHz { get; }
    public abstract uint HclkHz { get; }
    public abstract uint Apb1Divider { get; init; }
    public abstract uint Apb2Divider { get; init; }
    public abstract uint Apb3Divider { get; init; }
    public abstract uint Apb4Divider { get; init; }
    public virtual uint SdmmcKerHz => 0u;
    public virtual uint UsbKerHz => 0u;
    public virtual bool UsbCrsSync => false;
    public virtual FmcClockSource FmcSource { get; init; } = FmcClockSource.D1Hclk;
    public virtual uint FmcKerHz => HclkHz;
    public virtual OspiClockSource OspiSource { get; init; } = OspiClockSource.D1Hclk;
    public virtual uint OspiKerHz => HclkHz;
    public virtual I2c1235ClockSource I2c1235Source { get; init; } = I2c1235ClockSource.D2Pclk1;
    public virtual I2c4ClockSource I2c4Source { get; init; } = I2c4ClockSource.D3Pclk1;
    public virtual uint I2c1235KerHz => 0u;
    public virtual uint I2c4KerHz => 0u;
    public virtual AdcClockSource AdcSource { get; init; } = AdcClockSource.None;
    public virtual uint AdcKerHz => 0u;
    public virtual FdcanClockSource FdcanSource { get; init; } = FdcanClockSource.None;
    public virtual uint FdcanKerHz => 0u;
    public virtual uint Pll2PHz => 0u;
    public virtual uint Pll2QHz => 0u;
    public virtual uint TimApb1KernelHz => 0u;
    public virtual uint TimApb2KernelHz => 0u;

    public abstract void Validate();
    public abstract uint UartKernelHz(UartPeripheral instance, UartClockSource source);
    public virtual uint SpiKernelHz(SPIPeripheral instance) =>
        throw new InvalidDataException($"OSCFG_CLOCK: unsupported SPI kernel clock for {instance.Name}");
    public virtual uint SdmmcKernelHz(SDMMCPeripheral instance) =>
        throw new InvalidDataException($"OSCFG_CLOCK: unsupported SDMMC kernel clock for {instance.Name}");
    public virtual uint UsbKernelHz(USBPeripheral instance) =>
        throw new InvalidDataException($"OSCFG_CLOCK: unsupported USB kernel clock for {instance.Name}");
    public virtual uint FmcKernelHz(FMCPeripheral instance) =>
        throw new InvalidDataException($"OSCFG_CLOCK: unsupported FMC kernel clock for {instance.Name}");
    public virtual uint OspiKernelHz(OCTOSPIPeripheral instance) =>
        throw new InvalidDataException($"OSCFG_CLOCK: unsupported OCTOSPI kernel clock for {instance.Name}");
    public virtual uint I2cKernelHz(I2CPeripheral instance) =>
        throw new InvalidDataException($"OSCFG_CLOCK: unsupported I2C kernel clock for {instance.Name}");
    public virtual uint TimKernelHz(TIMPeripheral instance) =>
        throw new InvalidDataException($"OSCFG_CLOCK: unsupported TIM kernel clock for {instance.Name}");
    public virtual uint AdcKernelHz(ADCPeripheral instance) =>
        throw new InvalidDataException($"OSCFG_CLOCK: unsupported ADC kernel clock for {instance.Name}");
    public virtual uint FdcanKernelHz(FDCANPeripheral instance) =>
        throw new InvalidDataException($"OSCFG_CLOCK: unsupported FDCAN kernel clock for {instance.Name}");
    public abstract IReadOnlyDictionary<string, string> HalFields(
        IEnumerable<(UartPeripheral Instance, UartClockSource Source)> selection);
}

public sealed partial class PartSelection
{
    private readonly Dictionary<string, ChipPin> pins;
    private readonly Dictionary<string, Peripheral> instances;
    private readonly Func<ChipPin, string, uint> lookupAf;

    internal PartSelection(string part, string package, string sourceXml, string sourceSha256,
        string nuttxPart, int flashBytes, string core, string architecture, string isa, IReadOnlyList<string> errata,
        int extIrqCount, uint cacheLineBytes, uint axiSramBytes, bool supportsAxiSramWorkaround,
        Func<ChipPin, string, uint> lookupAlternateFunction,
        Func<PartSelection, Peripheral[]> createPeripherals, ChipPinData[] gpio,
        uint flashBase = 0x08000000u, uint axiSramBase = 0x24000000u)
    {
        Part = part;
        Package = package;
        SourceXml = sourceXml;
        SourceSha256 = sourceSha256;
        NuttxPart = nuttxPart;
        FlashBase = flashBase;
        FlashBytes = flashBytes;
        Core = core;
        Architecture = architecture;
        Isa = isa;
        Errata = errata;
        ExtIrqCount = extIrqCount;
        CacheLineBytes = cacheLineBytes;
        AxiSramBase = axiSramBase;
        AxiSramBytes = axiSramBytes;
        SupportsAxiSramWorkaround = supportsAxiSramWorkaround;
        lookupAf = lookupAlternateFunction;
        pins = gpio.ToDictionary(pin => pin.Name.Split('(', '-')[0], pin => new ChipPin(this,
            pin.Name, pin.PhysicalPosition, Array.AsReadOnly(pin.Signals)), StringComparer.Ordinal);
        instances = createPeripherals(this).ToDictionary(p => p.Name, StringComparer.Ordinal);
        AvailableInstances = Array.AsReadOnly(instances.Keys.Order(StringComparer.Ordinal).ToArray());
    }

    public string Part { get; }
    public string Package { get; }
    public string NuttxPart { get; }
    public string Core { get; }
    public string Architecture { get; }
    public string Isa { get; }
    public IReadOnlyList<string> Errata { get; }
    public uint FlashBase { get; }
    public int FlashBytes { get; }
    public int ExtIrqCount { get; }
    public uint CacheLineBytes { get; }
    public uint AxiSramBase { get; }
    public uint AxiSramBytes { get; }
    public bool SupportsAxiSramWorkaround { get; }
    public string SourceXml { get; }
    public string SourceSha256 { get; }
    public IReadOnlyList<string> AvailableInstances { get; }

    internal uint LookupAlternateFunction(ChipPin pin, string signal) => lookupAf(pin, signal);
    internal Peripheral GpioPort(char bank) => Instance<Peripheral>("GPIO" + bank);
    private ChipPin Pin(string name) => pins.TryGetValue(name, out var pin) ? pin :
        throw new InvalidDataException($"OSCFG_REFERENCE: {Part} {Package}, board device tree chip.{name}: pin is not bonded ({SourceXml})");
    private T Instance<T>(string name) where T : Peripheral =>
        instances.TryGetValue(name, out var instance) ? (T)instance :
            throw new InvalidDataException($"OSCFG_REFERENCE: {Part} {Package}, board device tree chip.{name}: peripheral unavailable");
}

public sealed partial class ChipPin
{
    internal ChipPin(PartSelection part, string name, int position, ReadOnlyCollection<string> signals)
        => (Part, Name, PhysicalPosition, Signals) = (part, name, position, signals);
    public PartSelection Part { get; }
    public string Name { get; }
    public int PhysicalPosition { get; }
    public string PadName => Name.Split('(', '-')[0];
    public bool IsAnalogSwitchPad => PadName.EndsWith("_C", StringComparison.Ordinal);
    public string GpioName => Name.Split('(', '-', '_')[0];
    public uint PortIndex => (uint)(Name[1] - 'A');
    public uint Line => uint.Parse(GpioName.AsSpan(2), CultureInfo.InvariantCulture);
    public uint PinId => checked((PortIndex << 4) | Line);
    public string PortMacro => Part.GpioPort(Name[1]).InstanceMacro;
    public IReadOnlyList<string> Signals { get; }
    public uint AlternateFunction(string signal) => Part.LookupAlternateFunction(this, signal);
}

public abstract class Peripheral
{
    internal Peripheral(PartSelection part, string name, string instanceMacro, string source)
        => (Part, Name, InstanceMacro, Source) = (part, name, instanceMacro, source);
    public PartSelection Part { get; }
    public string Name { get; }
    public string InstanceMacro { get; }
    public string Source { get; }
}

public sealed class UartPeripheral : Peripheral
{
    private readonly int? rxRequest;
    private readonly int? txRequest;
    internal UartPeripheral(PartSelection part, string name, string instanceMacro, string source,
        uint instanceNumber, uint registerBase, int irq, int? rx, int? tx)
        : base(part, name, instanceMacro, source)
        => (InstanceNumber, RegisterBase, InterruptNumber, rxRequest, txRequest) = (instanceNumber, registerBase, irq, rx, tx);
    public uint InstanceNumber { get; }
    public uint RegisterBase { get; }
    public int InterruptNumber { get; }
    public int RxDmaRequestNumber => rxRequest ?? throw NoDma1("RX");
    public int TxDmaRequestNumber => txRequest ?? throw NoDma1("TX");
    private InvalidDataException NoDma1(string direction) =>
        new($"OSCFG_REFERENCE: {Part.Part} {Name}.{direction} has no DMA1/2 request");
}

internal sealed record HalFieldValue(string Name, string Value, string? MacroSource,
    int MacroLine, string DeclarationSource, int DeclarationLine);
