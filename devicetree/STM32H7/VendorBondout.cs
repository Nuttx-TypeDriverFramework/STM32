using System.Security.Cryptography;
using System.Xml.Linq;

namespace ST.STM32.STM32H7;

internal static class VendorBondout
{
    internal static ChipPinData[] Read(string file, string package, int flashBytes, string sha256)
    {
        using var stream = typeof(VendorBondout).Assembly.GetManifestResourceStream(file)
            ?? throw new InvalidDataException($"OSCFG_REFERENCE: missing embedded ST bondout {file}");
        if (Convert.ToHexString(SHA256.HashData(stream)) != sha256)
            throw new InvalidDataException($"OSCFG_REFERENCE: {file}: source hash mismatch");
        stream.Position = 0;
        var mcu = XDocument.Load(stream).Root ?? throw new InvalidDataException($"{file}: missing MCU");
        var ns = mcu.Name.Namespace;
        if ((string?)mcu.Attribute("Package") != package ||
            (string?)mcu.Attribute("RefName") != Path.GetFileNameWithoutExtension(file) ||
            (int?)mcu.Element(ns + "Flash") * 1024 != flashBytes)
            throw new InvalidDataException($"OSCFG_REFERENCE: {file}: package, flash or MCU mismatch");

        var pins = mcu.Elements(ns + "Pin")
            .Where(pin => int.TryParse((string?)pin.Attribute("Position"), out _))
            .Select(pin => (Position: (int)pin.Attribute("Position")!, Pin: pin))
            .OrderBy(pair => pair.Position).ToArray();
        if (!package.StartsWith("LQFP", StringComparison.Ordinal) ||
            !int.TryParse(package.AsSpan(4), out int count) ||
            !pins.Select(pair => pair.Position).SequenceEqual(Enumerable.Range(1, count)))
            throw new InvalidDataException($"OSCFG_REFERENCE: {file}: incomplete/duplicate physical positions");

        var gpio = pins.Where(pair => (string?)pair.Pin.Attribute("Type") == "I/O")
            .Select(pair => new ChipPinData((string)pair.Pin.Attribute("Name")!, pair.Position,
                pair.Pin.Elements(ns + "Signal").Select(s => (string)s.Attribute("Name")!).ToArray()))
            .Where(pin => pin.Signals.Contains("GPIO")).ToArray();
        if (gpio.Length != (int?)mcu.Element(ns + "IONb") ||
            gpio.Select(pin => pin.Name.Split('(', '-')[0]).Distinct().Count() != gpio.Length)
            throw new InvalidDataException($"OSCFG_REFERENCE: {file}: incomplete/duplicate GPIO bondout");
        return gpio;
    }
}
