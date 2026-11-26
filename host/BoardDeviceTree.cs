using Nuttx.DeviceTree;
using ST.STM32.STM32H7.Hal;

namespace ST.STM32.STM32H7.Host;

public enum UartTransport { Pio, Irq, Dma }
public enum UartPinPull { None, Up, Down }
public enum UartPinDrive { PushPull, OpenDrain }
public enum UartPinSpeed { Low = 0, Medium = 1, High = 2, VeryHigh = 3 }
public enum Stm32H7DmaPriority { Low, Medium, High, VeryHigh }

public readonly record struct UartDmaRoutes(ChipDmaStream? Rx = null, ChipDmaStream? Tx = null,
    Stm32H7DmaPriority RxPriority = Stm32H7DmaPriority.Low,
    Stm32H7DmaPriority TxPriority = Stm32H7DmaPriority.Low)
{
    internal void Validate(PartSelection chip, bool needRx, bool needTx)
    {
        bool ValidStream(ChipDmaStream? s) => s is not null && (s.Controller == chip.DMA1 || s.Controller == chip.DMA2);
        if ((needRx && !ValidStream(Rx)) || (!needRx && Rx is not null && !ValidStream(Rx)) ||
            (needTx && !ValidStream(Tx)) || (!needTx && Tx is not null && !ValidStream(Tx)) ||
            (needRx && needTx && Rx == Tx))
            throw new InvalidDataException("OSCFG_REFERENCE: UART RX and TX require distinct DMA1/DMA2 streams 0..7");
    }
}

public readonly record struct UartNvic(byte Uart = 8, byte RxDma = 8, byte TxDma = 8)
{
    internal void Validate(string instance, bool needRxDma, bool needTxDma)
    {
        // BASEPRI masks levels 8..15 when these NuttX handlers take their IRQ lock.
        if (Uart is < 8 or > 15 ||
            (needRxDma && RxDma is < 8 or > 15) ||
            (needTxDma && TxDma is < 8 or > 15))
            throw new InvalidDataException($"OSCFG_REFERENCE: {instance}.Nvic and DMA IRQs require NuttX normal priority levels 8..15");
    }
}

public sealed record BoardUart
{
    public BoardUart() { }
    public BoardUart(UartTransport transport) => RxTransport = TxTransport = transport;

    public UartDmaRoutes Dma { get; init; }
    public UartNvic Nvic { get; init; } = new(Uart: 8, RxDma: 8, TxDma: 8);
    public bool Enabled { get; init; } = true;
    public required UartPeripheral Instance { get; init; }
    public required ChipPin Tx { get; init; }
    public required ChipPin Rx { get; init; }
    public UartPinPull PinPull { get; init; } = UartPinPull.Up;
    public UartPinDrive PinDrive { get; init; } = UartPinDrive.PushPull;
    public UartPinSpeed PinSpeed { get; init; } = UartPinSpeed.VeryHigh;
    public required string Path { get; init; }
    public UartClockSource? KernelSource { get; init; }
    public uint? ExpectedKernelHz { get; init; }
    public required UartInit Line { get; init; }
    public UartTransport RxTransport { get; init; } = UartTransport.Irq;
    public UartTransport TxTransport { get; init; } = UartTransport.Irq;
    public bool RxIdleAfterOneFrame { get; init; }
    public bool RxAllowBounce { get; init; }
    public bool TxAllowBounce { get; init; }
    public uint RxRingBytes { get; init; } = UartDefaults.RxRingBytes;
    public uint RxChunkBytes { get; init; } = UartDefaults.RxChunkBytes;
    public uint PacketSlots { get; init; } = UartDefaults.PacketSlots;
    public uint PacketBytes { get; init; } = UartDefaults.PacketBytes;
    public uint SessionSlots { get; init; } = UartDefaults.SessionSlots;
    public uint RequestSlots { get; init; } = UartDefaults.RequestSlots;
    public uint Subscribers { get; init; } = UartDefaults.Subscribers;
    public uint CopyTxBytes { get; init; } = UartDefaults.CopyTxBytes;
    public uint RxEvents { get; init; } = UartDefaults.RxEvents;
}

public sealed partial class BoardDeviceTree
{
    public required string BoardName { get; init; }
    public DmaPoolBudget? BouncePool { get; init; }
    public required PartSelection Chip { get; init; }
    public required Stm32H7ClockPlan Pll { get; init; }
    public IReadOnlyList<BoardUart> Uarts { get; init; } = [];
    public UartPeripheral? Console { get; init; }

    public PlatformHardware Build(BoardBuildContext context)
    {
        ArgumentNullException.ThrowIfNull(context);
        Validate();
        string authorFile = string.IsNullOrWhiteSpace(context.AuthorFile) ? "devicetree/board.cs" : context.AuthorFile;
        var hardware = Freeze(context, authorFile);
        hardware.Validate();
        return hardware;
    }

    private void Validate()
    {
        if (string.IsNullOrWhiteSpace(BoardName))
            throw new InvalidDataException("OSCFG_REFERENCE: BoardName is required.");
        if (Console is not null && Uarts.Count(u => u.Enabled && u.Instance == Console) != 1)
            throw new InvalidDataException("OSCFG_REFERENCE: this product requires an enabled console UART.");
        Pll.Validate();
        if (BouncePool is not null && (BouncePool.BlockBytes % Chip.CacheLineBytes != 0 ||
            (ulong)BouncePool.BlockBytes * BouncePool.BlockCount > Chip.AxiSramBytes))
            throw new InvalidDataException("OSCFG_BUDGET: BouncePool must fit AXI SRAM in whole cache lines");
        foreach (var u in Uarts.Where(u => u.Enabled))
            ValidateUart(u);
    }

    internal static UartClockSource ResolveKernelSource(BoardUart uart) =>
        uart.KernelSource ?? (Stm32H7SerialProjection.IsApb2Uart(uart.Instance.Name)
            ? UartClockSource.Pclk2
            : UartClockSource.Pclk1);

    private void ValidateUart(BoardUart Uart)
    {
        if (!Enum.IsDefined(Uart.RxTransport) || !Enum.IsDefined(Uart.TxTransport))
            throw new InvalidDataException($"OSCFG_REFERENCE: invalid transport on {Uart.Instance.Name}");
        Chip.ValidateUart(Uart.Instance, Uart.Tx, Uart.Rx, Uart.Line);
        bool needRxDma = Uart.RxTransport == UartTransport.Dma;
        bool needTxDma = Uart.TxTransport == UartTransport.Dma;
        Uart.Dma.Validate(Chip, needRxDma, needTxDma);
        Uart.Nvic.Validate(Uart.Instance.Name, needRxDma, needTxDma);
        var kernelSource = ResolveKernelSource(Uart);
        uint kernelHz = Pll.UartKernelHz(Uart.Instance, kernelSource);
        if ((Uart.ExpectedKernelHz is uint expectedHz && expectedHz != kernelHz) ||
            Uart.Line.BaudRate == 0 || (ulong)kernelHz < 16UL * Uart.Line.BaudRate ||
            (ulong)kernelHz > 65535UL * Uart.Line.BaudRate)
            throw new InvalidDataException($"OSCFG_CLOCK: {Uart.Instance.Name} kernel frequency or baud divisor does not match the selected clocks");
        ulong baud = Uart.Line.BaudRate;
        ulong divisor = (kernelHz + baud / 2) / baud;
        ulong actual = (kernelHz + divisor / 2) / divisor;
        if (100 * (actual > baud ? actual - baud : baud - actual) > 2 * baud)
            throw new InvalidDataException($"OSCFG_CLOCK: {Uart.Instance.Name} baud error exceeds two percent.");
        if (!Uart.Path.StartsWith("/dev/", StringComparison.Ordinal) ||
            Uart.Path.Skip(5).Any(c => !(char.IsAsciiLetterOrDigit(c) || c is '/' or '-' or '_')))
            throw new InvalidDataException($"OSCFG_REFERENCE: {Uart.Instance.Name}.Path invalid device path '{Uart.Path}'");
    }
}
