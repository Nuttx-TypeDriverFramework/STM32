using ST.STM32.STM32H7.Hal;

namespace ST.STM32.STM32H7
{
    internal sealed record ChipPinData(string Name, int PhysicalPosition, string[] Signals);

    public sealed class PartSelection
    {
        private readonly Dictionary<string, ChipPin> pins;
        internal PartSelection(string part, string package, string sourceXml, string sourceSha256,
            ChipPinData[] gpio)
        {
            Part = part;
            Package = package;
            SourceXml = sourceXml;
            SourceSha256 = sourceSha256;
            pins = gpio.ToDictionary(pin => pin.Name, pin => new ChipPin(this,
                pin.Name, pin.PhysicalPosition, pin.Signals), StringComparer.Ordinal);
        }
        public string Part { get; }
        public string Package { get; }
        internal string SourceXml { get; }
        internal string SourceSha256 { get; }
        internal ChipPin GeneratedPin(string name) => pins[name];


    }

    public sealed class ChipPin
    {
        internal ChipPin(PartSelection part, string name, int physicalPosition, string[] signals)
        {
            Part = part;
            Name = name;
            PhysicalPosition = physicalPosition;
            Signals = Array.AsReadOnly(signals);
        }
        internal PartSelection Part { get; }
        public string Name { get; }
        public int PhysicalPosition { get; }
        internal IReadOnlyList<string> Signals { get; }
    }

    public sealed class Peripheral
    {
        internal Peripheral(string name) => Name = name;
        public string Name { get; }
    }

    internal sealed record HalFieldValue(string Name, string Value, string? MacroSource,
        int MacroLine, string DeclarationSource, int DeclarationLine);
}
