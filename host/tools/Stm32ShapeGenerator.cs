using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.RegularExpressions;

namespace ST.STM32.STM32H7.Codegen;

internal static class Stm32ShapeGenerator
{
    internal static string Generate(string moduleRoot)
    {
        var shapePath = Path.Combine(moduleRoot, "host", "h723.host-shape.def");
        var metadata = JsonDocument.Parse(File.ReadAllText(Path.Combine(moduleRoot, "module.json")));
        if (metadata.RootElement.GetProperty("hostShapeSource").GetString() !=
            "host/h723.host-shape.def")
            throw Bad("module hostShapeSource mismatch");
        using var shape = JsonDocument.Parse(File.ReadAllText(shapePath));
        var root = shape.RootElement;
        if (root.GetProperty("formatVersion").GetInt32() != 1 ||
            root.GetProperty("family").GetString() != "STM32H723")
            throw Bad("unsupported H723 shape");
        var code = new StringBuilder("// Generated from host/h723.host-shape.def. Do not edit.\n")
            .AppendLine("namespace ST.STM32.STM32H7.STM32H723;");
        code.AppendLine("public static class H723Common\n{");
        foreach (var instance in root.GetProperty("commonInstances").EnumerateArray())
        {
            var name = instance.GetString() ?? throw Bad("null common instance");
            CheckIdentifier(name);
            code.Append("    public static ST.STM32.STM32H7.Peripheral ").Append(name)
                .Append(" { get; } = new(\"").Append(name).AppendLine("\");");
        }
        code.AppendLine("}");
        foreach (var part in root.GetProperty("parts").EnumerateArray())
        {
            var name = part.GetProperty("part").GetString() ?? throw Bad("null part");
            var package = part.GetProperty("package").GetString() ?? throw Bad("null package");
            var source = part.GetProperty("source").GetString() ?? throw Bad("null source");
            var expectedHash = part.GetProperty("sourceSha256").GetString() ?? throw Bad("null hash");
            CheckIdentifier(name);
            var actualHash = Convert.ToHexString(SHA256.HashData(
                File.ReadAllBytes(Path.Combine(moduleRoot, "host", "source", source))));
            if (actualHash != expectedHash) throw Bad($"{source}: source hash mismatch");
            var physical = part.GetProperty("pins").EnumerateArray().ToArray();
            var expectedPositions = package == "LQFP100" ? 100 :
                package == "LQFP144" ? 144 : throw Bad($"{name}: unsupported package");
            if (physical.Length != expectedPositions ||
                physical.Select(pin => pin.GetProperty("position").GetInt32())
                    .Order().Where((position, index) => position != index + 1).Any())
                throw Bad($"{name}: incomplete/duplicate physical positions");
            var gpio = physical.Where(pin => pin.GetProperty("isGpio").GetBoolean()).ToArray();
            var expectedGpio = package == "LQFP100" ? 82 : 114;
            if (gpio.Length != expectedGpio ||
                gpio.Select(pin => pin.GetProperty("name").GetString()).Distinct().Count() != expectedGpio ||
                gpio.Select(pin => MemberName(pin.GetProperty("name").GetString()!))
                    .Distinct().Count() != expectedGpio)
                throw Bad($"{name}: incomplete/duplicate GPIO bondout");
            code.Append("public static class ").Append(name).AppendLine("\n{");
            code.Append("    public static ST.STM32.STM32H7.PartSelection Chip { get; } = new(\"")
                .Append(name).Append("\", \"").Append(package).Append("\", \"")
                .Append(source).Append("\", \"").Append(expectedHash).AppendLine("\",");
            code.AppendLine("    [");
            foreach (var pin in gpio)
            {
                var pinName = pin.GetProperty("name").GetString() ?? throw Bad("null GPIO");
                CheckIdentifier(MemberName(pinName));
                var signals = pin.GetProperty("signals").EnumerateArray()
                    .Select(item => item.GetString() ?? throw Bad("null signal"))
                    .ToArray();
                code.Append("        new(\"").Append(pinName).Append("\", ")
                    .Append(pin.GetProperty("position").GetInt32()).Append(", [")
                    .Append(string.Join(", ", signals.Select(signal => JsonSerializer.Serialize(signal))))
                    .AppendLine("]),");
            }
            code.AppendLine("    ]);");
            foreach (var pin in gpio)
            {
                var pinName = pin.GetProperty("name").GetString();
                code.Append("    public static ST.STM32.STM32H7.ChipPin ").Append(MemberName(pinName!))
                    .Append(" { get; } = Chip.GeneratedPin(\"").Append(pinName).AppendLine("\");");
            }
            code.AppendLine("}");
        }
        return code.ToString();
    }

    private static void CheckIdentifier(string value)
    {
        if (!Regex.IsMatch(value, @"^[A-Za-z_]\w*$")) throw Bad($"invalid C# member {value}");
    }
    private static string MemberName(string value) => Regex.Replace(value, @"[^A-Za-z0-9_]", "_");
    private static InvalidDataException Bad(string value) => new("OSCFG_SCHEMA_VERSION: " + value);
}
