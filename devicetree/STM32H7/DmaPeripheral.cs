namespace ST.STM32.STM32H7;

public sealed class DmaPeripheral : Peripheral
{
    private readonly ChipDmaStream[] streams;
    internal DmaPeripheral(PartSelection part, string name, string instanceMacro, string source, uint masterId, int[] irqs)
        : base(part, name, instanceMacro, source)
    {
        if (irqs.Length != 8)
            throw new InvalidDataException($"OSCFG_REFERENCE: {name} requires eight DMA stream IRQs");
        MasterId = masterId;
        streams = irqs.Select((irq, index) => new ChipDmaStream(this, index, irq)).ToArray();
    }
    public uint MasterId { get; }
    public ChipDmaStream Stream0 => streams[0];
    public ChipDmaStream Stream1 => streams[1];
    public ChipDmaStream Stream2 => streams[2];
    public ChipDmaStream Stream3 => streams[3];
    public ChipDmaStream Stream4 => streams[4];
    public ChipDmaStream Stream5 => streams[5];
    public ChipDmaStream Stream6 => streams[6];
    public ChipDmaStream Stream7 => streams[7];
}

public sealed class ChipDmaStream
{
    internal ChipDmaStream(DmaPeripheral controller, int number, int interruptNumber)
        => (Controller, Number, InterruptNumber) = (controller, number, interruptNumber);
    public DmaPeripheral Controller { get; }
    public int Number { get; }
    public int InterruptNumber { get; }
}
