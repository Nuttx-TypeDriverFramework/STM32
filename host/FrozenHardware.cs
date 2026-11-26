using System.Globalization;
using System.Text;
using Nuttx.DeviceTree;

namespace ST.STM32.STM32H7.Host;

public sealed partial class BoardDeviceTree
{
    private const ulong RccProviderDeviceId = 100UL;
    private const uint CpuCoreClockResourceId = 0xffffu;
    private const uint CpuMasterId = 1u;

    private static ulong ComputeProductId(string boardName)
    {
        ulong hash = 14695981039346656037UL;
        foreach (byte b in Encoding.UTF8.GetBytes(boardName))
            hash = (hash ^ b) * 1099511628211UL;
        return hash == 0UL ? 1UL : hash;
    }

    private PlatformHardware Freeze(BoardBuildContext context, string authorFile)
    {
        if (Chip.Errata.Count != 0)
            throw new InvalidDataException($"Unsupported startup errata for {Chip.NuttxPart}: {string.Join(", ", Chip.Errata)}");

        ulong productId = ComputeProductId(BoardName);
        var domain = new PlatformDomain(productId, 1, "arm," + Chip.Core,
            RccProviderDeviceId, CpuCoreClockResourceId, CpuMasterId);
        var uarts = Uarts.Where(u => u.Enabled).Select(u => FreezeUart(u, authorFile)).ToArray();
        var clocks = new ClockSelection(Pll.HseCrystalHz, Pll.CpuHz, Pll.HclkHz,
            [Pll.Apb1Divider, Pll.Apb2Divider, Pll.Apb3Divider, Pll.Apb4Divider]);
        static string PeripheralName(string instance) =>
            instance.Length == 5 && instance.StartsWith("GPIO", StringComparison.Ordinal)
                ? "gpio-" + char.ToLowerInvariant(instance[4]) : instance.ToLowerInvariant();
        string[] peripherals = Chip.AvailableInstances.Select(PeripheralName).Order(StringComparer.Ordinal).ToArray();
        IDeviceNode[] nodes = [.. uarts];
        string cmsisPartDefine = Chip.NuttxPart.Length >= 9 ? Chip.NuttxPart[..9] + "xx" : Chip.NuttxPart + "xx";

        return new PlatformHardware(1, BoardName, Chip.Part, Chip.NuttxPart, Chip.Package, Chip.Core,
            Chip.Architecture, Chip.Isa, checked((uint)Chip.FlashBytes),
            peripherals,
            Chip.Errata.ToArray(), domain, clocks, nodes, new(Console?.Name ?? ""), context.Project,
            Pll.HalFields(Uarts.Where(u => u.Enabled).Select(u => (u.Instance, ResolveKernelSource(u))))
               .Select(f => new VendorHalSelection("clock." + f.Key, f.Value)).Concat([
                    new VendorHalSelection("clock.SupportsAxiSramWorkaround", Chip.SupportsAxiSramWorkaround.ToString()),
                    new VendorHalSelection("cpu.ExtIrqCount", Chip.ExtIrqCount.ToString(CultureInfo.InvariantCulture))]).ToArray(),
            BouncePool: BouncePool)
        {
            ArchFamily = "armv7-m",
            ChipId = "stm32h7",
            CpuFlags = "-mcpu=cortex-m7 -mthumb",
            CmsisPartDefine = cmsisPartDefine,
            LinkerScript = context.LinkerScript,
            BoardHeaderFile = context.BoardHeader,
            ConfigSymbols = FreezeConfigSymbols(),
            ConfigRequirements = FreezeConfigRequirements(uarts, peripherals, authorFile),
            Exporter = new Stm32H7PlatformExporter()
        };
    }

    private ConfigSymbol[] FreezeConfigSymbols()
    {
        string archUpper = Chip.Architecture.ToUpperInvariant();
        string boardSymbol = "ARCH_BOARD_" + BoardName.ToUpperInvariant().Replace('-', '_');
        uint cpuKhz = Math.Max(1u, Pll.CpuHz / 1000u);
        uint loopsPerMsec = Math.Max(1u, Pll.CpuHz / 110_000u);

        return
        [
            new("ARCH", "string", Chip.Architecture),
            new("ARCH_" + archUpper, "bool", "y"),
            new("ARCH_FAMILY", "string", "armv7-m"),
            new("ARCH_CHIP", "string", "stm32h7"),
            new("ARCH_BOARD", "string", BoardName),
            new("ARCH_ARMV7M", "bool", "y"),
            new("ARCH_CORTEXM7", "bool", "y"),
            new("ARM_THUMB", "bool", "y"),
            new("NCPUS", "int", "1"),
            new("ENDIAN_BIG", "bool", "n"),
            new("ARCH_CHIP_STM32H7", "bool", "y"),
            new("ARCH_CHIP_" + Chip.NuttxPart, "bool", "y"),
            new(boardSymbol, "bool", "y"),
            new("ARCH_HAVE_MPU", "bool", "y"),
            new("ARM_HAVE_MPU_UNIFIED", "bool", "y"),
            new("ARM_MPU_NREGIONS", "int", "16"),
            new("ARCH_HAVE_FPU", "bool", "y"),
            new("ARCH_HAVE_DPFPU", "bool", "y"),
            new("ARCH_HAVE_LAZYFPU", "bool", "y"),
            new("ARM_HAVE_DSP", "bool", "y"),
            new("ARMV7M_HAVE_ICACHE", "bool", "y"),
            new("ARMV7M_HAVE_DCACHE", "bool", "y"),
            new("ARMV7M_HAVE_ITCM", "bool", "y"),
            new("ARMV7M_HAVE_DTCM", "bool", "y"),
            new("ARMV7M_HAVE_STACKCHECK", "bool", "y"),
            new("ARCH_HAVE_TICKLESS", "bool", "y"),
            new("ARCH_HAVE_TIMEKEEPING", "bool", "y"),
            new("ARCH_HAVE_RAMVECTORS", "bool", "y"),
            new("ARCH_HAVE_RAMFUNCS", "bool", "y"),
            new("TIMER", "bool", "y"),
            new("TIMER_ARCH", "bool", "y"),
            new("ARMV7M_SYSTICK", "bool", "y"),
            new("ARCH_CPUINFO_FREQ_KHZ", "int", cpuKhz.ToString(CultureInfo.InvariantCulture)),
            new("BOARD_LOOPSPERMSEC", "int", loopsPerMsec.ToString(CultureInfo.InvariantCulture)),
            new("RAM_START", "hex", $"0x{Chip.AxiSramBase:x8}"),
            new("RAM_SIZE", "int", Chip.AxiSramBytes.ToString(CultureInfo.InvariantCulture)),
            new("FLASH_START", "hex", $"0x{Chip.FlashBase:x8}"),
            new("FLASH_SIZE", "int", Chip.FlashBytes.ToString(CultureInfo.InvariantCulture)),
        ];
    }

    private ConfigRequirement[] FreezeConfigRequirements(UartDeviceNode[] uarts, string[] peripherals, string authorFile)
    {
        var requirements = new List<ConfigRequirement>();
        if (uarts.Length > 0)
        {
            string[] uartSources = uarts.Select(u => $"{u.Source}: {u.Instance} enabled").ToArray();
            requirements.Add(new("OS_UART", DefaultValue: true, Required: true, uartSources));
        }
        if (Console is not null && uarts.Any(u => u.Instance == Console.Name))
        {
            requirements.Add(new("OS_CONSOLE", DefaultValue: true, Required: false,
                [$"{BoardName}/{authorFile}:Console={Console.Name}"]));
        }
        var peripheralSet = new HashSet<string>(peripherals, StringComparer.OrdinalIgnoreCase);
        bool hasDma = uarts.Length > 0 && (peripheralSet.Contains("dma1") || peripheralSet.Contains("dma2"));
        if (hasDma)
        {
            var dmaSources = new List<string>();
            foreach (var u in uarts)
            {
                if (u.RxTransport == "dma") dmaSources.Add($"{u.RxTransportSource}: {u.Instance}.RxTransport=Dma");
                if (u.TxTransport == "dma") dmaSources.Add($"{u.TxTransportSource}: {u.Instance}.TxTransport=Dma");
            }
            bool requiresDma = dmaSources.Count > 0;
            requirements.Add(new("OS_DMA", DefaultValue: requiresDma, Required: requiresDma, dmaSources.ToArray()));
        }
        return requirements.ToArray();
    }

    private UartDeviceNode FreezeUart(BoardUart Uart, string authorFile)
    {
        string author = $"{BoardName}/{authorFile}:Uarts[{Uart.Instance.Name}].";
        uint periphId = Uart.Instance.InstanceNumber;
        if (periphId == 0u)
            throw new InvalidDataException($"OSCFG_REFERENCE: unsupported UART instance {Uart.Instance.Name}");
        var Dma = Uart.Dma;
        var Nvic = Uart.Nvic;
        string instance = Uart.Instance.Name;

        PinSelection Pin(ChipPin pin, string direction) => new(pin.GpioName, pin.PhysicalPosition,
            pin.PinId, pin.AlternateFunction(instance + "_" + direction),
            Uart.PinPull.ToString(), Uart.PinDrive.ToString(), (uint)Uart.PinSpeed);
        static uint StreamChannelId(ChipDmaStream s) =>
            checked((s.Controller.MasterId - 2u) * 8u + (uint)s.Number);
        DmaSelection Route(string direction, ChipDmaStream? stream, byte priority, int request, uint resourceId, bool allowBounce) =>
            stream is null
                ? DmaSelection.None with { AllowBounce = allowBounce }
                : new(stream.Controller.Name, stream.Number, instance + "_" + direction, request,
                    new($"{stream.Controller.Name}_Stream{stream.Number}", stream.InterruptNumber, priority),
                    resourceId, checked((uint)request), StreamChannelId(stream), stream.Controller.MasterId,
                    allowBounce);
        var line = Stm32H7UartRoute.UartInitFields(Uart.Line);
        var (parity, stop) = Stm32H7UartRoute.ByteStreamFormat(line);
        uint frameHalfBits = 2u * (9u + (parity == "none" ? 0u : 1u)) + stop;
        if (Uart.RxTransport == UartTransport.Pio &&
            Stm32H7UartRoute.MaximumPolledRxTickUs(Uart.Line.BaudRate, frameHalfBits) < 10_000u)
            throw new InvalidDataException($"OSCFG_BUDGET: {instance}.RxTransport PIO exceeds the FIFO service rate at a 10 ms tick");
        uint idleUs = Uart.RxIdleAfterOneFrame ?
            (uint)(((ulong)frameHalfBits * 500_000 + Uart.Line.BaudRate - 1) / Uart.Line.BaudRate) : 0;

        var kernelSource = ResolveKernelSource(Uart);
        uint kernelHz = Uart.ExpectedKernelHz ?? Pll.UartKernelHz(Uart.Instance, kernelSource);

        var uart = new UartDeviceNode(
            instance, Uart.Path, Stm32H7PlatformDescriptionEmitter.UartCompatible,
            DeviceId: periphId,
            ClockResourceId: periphId, PinResourceId: periphId, IrqResourceId: periphId,
            kernelSource.ToString(), kernelHz,
            Pin(Uart.Tx, "TX"), Pin(Uart.Rx, "RX"),
            new(instance, Uart.Instance.InterruptNumber, Nvic.Uart),
            Route("RX", Dma.Rx, Nvic.RxDma, Uart.Instance.RxDmaRequestNumber, periphId * 2u - 1u, Uart.RxAllowBounce),
            Route("TX", Dma.Tx, Nvic.TxDma, Uart.Instance.TxDmaRequestNumber, periphId * 2u, Uart.TxAllowBounce),
            Uart.RxTransport.ToString().ToLowerInvariant(), Uart.TxTransport.ToString().ToLowerInvariant(),
            Uart.Line.BaudRate, 8, parity, stop, "none", "off", "raw-chunk", "none",
            new(Uart.RxRingBytes, Uart.RxChunkBytes, Chip.CacheLineBytes, Uart.PacketSlots, Uart.PacketBytes,
                Uart.SessionSlots, Uart.RequestSlots, Uart.Subscribers, Uart.CopyTxBytes, Uart.RxEvents),
            author + nameof(Uart.Instance), author + nameof(Uart.RxTransport), author + nameof(Uart.TxTransport),
            Uart.Enabled, RxIdleUs: idleUs);
        return uart with
        {
            Hal = Stm32H7SerialProjection.HalFields(uart, Uart.Instance.InstanceNumber, Uart.Instance.RegisterBase,
                Uart.Tx.PortMacro, Uart.Rx.PortMacro, Uart.Instance.InstanceMacro, line, Dma.RxPriority, Dma.TxPriority)
        };
    }
}
