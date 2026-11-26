using System.Diagnostics;
using System.Text;
using System.Text.RegularExpressions;

namespace ST.STM32.STM32H7.Codegen;

internal static class Stm32HalInitGenerator
{
    private static readonly (string Family, string Header)[] Targets =
    [
        ("Uart", "stm32h7xx_hal_uart.h"),
        ("Spi", "stm32h7xx_hal_spi.h"),
        ("Fdcan", "stm32h7xx_hal_fdcan.h")
    ];

    internal static string DefaultPartDefine(string moduleRoot)
    {
        var umbrella = Path.Combine(moduleRoot, "hal", "CMSIS", "Device", "ST", "STM32H7xx", "Include", "stm32h7xx.h");
        var text = File.ReadAllText(umbrella);
        var match = Regex.Match(text, @"\bdefined\((STM32H7\w+xx)\)");
        return match.Success ? match.Groups[1].Value : throw Bad("stm32h7xx.h lacks CMSIS part guard");
    }

    internal static string Generate(string moduleRoot, string compiler, string partDefine)
    {
        var inc = Path.Combine(moduleRoot, "hal", "STM32H7xx_HAL_Driver", "Inc");
        var cmsis = Path.Combine(moduleRoot, "hal", "CMSIS");
        var includes = new[] { "stm32h7xx_hal_uart.h", "stm32h7xx_hal_uart_ex.h",
            "stm32h7xx_hal_spi.h", "stm32h7xx_hal_spi_ex.h", "stm32h7xx_hal_fdcan.h", "stm32h7xx_hal_dma.h" };
        var unit = string.Concat(includes.Where(name => File.Exists(Path.Combine(inc, name)))
            .Select(name => $"#include \"{name}\"\n"));
        var expanded = Preprocess(compiler, inc, cmsis, partDefine, unit, false);
        var defines = Preprocess(compiler, inc, cmsis, partDefine, unit, true);
        var active = Regex.Matches(defines,
            @"^#define\s+([A-Za-z_]\w*)", RegexOptions.Multiline)
            .Select(m => m.Groups[1].Value).ToHashSet(StringComparer.Ordinal);
        var code = new StringBuilder("// Generated from pinned STM32H7xx HAL/CMSIS. Do not edit.\n")
            .AppendLine("namespace ST.STM32.STM32H7.Hal;");
        var projector = new StringBuilder("internal static class HalFieldProjector\n{\n");
        foreach (var (family, header) in Targets)
        {
            var source = File.ReadAllText(Path.Combine(inc, header));
            var body = Regex.Match(source,
                $@"typedef\s+struct\s*\{{(?<body>[^{{}}]*)\}}\s*{family.ToUpperInvariant()}_InitTypeDef\s*;",
                RegexOptions.Singleline);
            if (!body.Success || !expanded.Contains($"{family.ToUpperInvariant()}_InitTypeDef;", StringComparison.Ordinal))
                throw Bad($"{header}: selected target lacks InitTypeDef");
            var text = body.Groups["body"].Value;
            if (Regex.IsMatch(text, @"^\s*#", RegexOptions.Multiline))
                throw Bad($"{header}: conditional fields need selected-target parsing");
            var fields = Regex.Matches(text,
                @"(?<type>uint32_t|FunctionalState)\s+(?<name>[A-Za-z_]\w*)\s*;(?<doc>\s*/\*!<.*?\*/)?",
                RegexOptions.Singleline).Cast<Match>().ToArray();
            var residue = Regex.Replace(text, @"/\*.*?\*/", " ", RegexOptions.Singleline);
            residue = Regex.Replace(residue, @"(?:uint32_t|FunctionalState)\s+[A-Za-z_]\w*\s*;", " ");
            if (fields.Length == 0 || !string.IsNullOrWhiteSpace(residue) ||
                fields.Select(f => f.Groups["name"].Value).Distinct().Count() != fields.Length)
                throw Bad($"{header}: unsupported or duplicate InitTypeDef field");

            var ex = header.Replace(".h", "_ex.h", StringComparison.Ordinal);
            var sources = new List<(string, string)> { (header, source) };
            if (File.Exists(Path.Combine(inc, ex)))
                sources.Add((ex, File.ReadAllText(Path.Combine(inc, ex))));
            var groups = ParseGroups(sources, active);
            var choices = new Dictionary<string, (string Macro, string Source, int Line)[]>();
            var rows = new List<string>();
            code.Append("public sealed class ").Append(family).AppendLine("Init\n{");
            projector.Append("    internal static HalFieldValue[] ").Append(family).Append('(')
                .Append(family).AppendLine("Init value)\n    {")
                .AppendLine("        ArgumentNullException.ThrowIfNull(value);");
            foreach (var field in fields)
            {
                var name = field.Groups["name"].Value;
                var doc = field.Groups["doc"].Value;
                var reference = Regex.Match(doc, @"@ref\s+([A-Za-z_]\w*)");
                var categorical = field.Groups["type"].Value == "FunctionalState" || reference.Success;
                if (field.Groups["type"].Value == "FunctionalState")
                {
                    if (!expanded.Contains("} FunctionalState;", StringComparison.Ordinal))
                        throw Bad("FunctionalState absent from selected closure");
                    choices.Add(name, [("DISABLE", "hal/CMSIS/Device/ST/STM32H7xx/Include/stm32h7xx.h", 188),
                        ("ENABLE", "hal/CMSIS/Device/ST/STM32H7xx/Include/stm32h7xx.h", 189)]);
                }
                else if (reference.Success && groups.TryGetValue(reference.Groups[1].Value, out var macros))
                    choices.Add(name, macros);
                else if (reference.Success)
                    throw Bad($"{header}: {name} references unavailable group {reference.Groups[1].Value}");
                var headerSource = $"hal/STM32H7xx_HAL_Driver/Inc/{header}";
                var fieldLine = Line(source, body.Groups["body"].Index + field.Index);
                code.Append("    public required ").Append(categorical ? family + name + "Choice" : "uint")
                    .Append(' ').Append(name).AppendLine(" { get; init; }");
                if (!categorical)
                {
                    var range = Regex.Match(doc, @"between\s+(\d+)\s+and\s+(\d+)", RegexOptions.IgnoreCase);
                    uint min = range.Success ? uint.Parse(range.Groups[1].Value) :
                        family == "Uart" && name == "BaudRate" ? 1u : 0u;
                    uint max = range.Success ? uint.Parse(range.Groups[2].Value) : uint.MaxValue;
                    var odd = family == "Spi" && name == "CRCPolynomial";
                    if (odd) { min = 1; max = 65535; }
                    projector.Append("        if (value.").Append(name).Append(" < ").Append(min)
                        .Append("u || value.").Append(name).Append(" > ").Append(max).Append('u');
                    if (odd) projector.Append(" || (value.").Append(name).Append(" & 1u) == 0u");
                    projector.Append(") throw new InvalidDataException(\"OSCFG_RANGE: ")
                        .Append(family).Append('.').Append(name).AppendLine("\");");
                }
                else
                    projector.Append("        ArgumentNullException.ThrowIfNull(value.")
                        .Append(name).AppendLine(");");
                rows.Add($"            new(\"{name}\", " +
                    (categorical ? $"value.{name}.Macro, value.{name}.Source, value.{name}.Line" :
                        $"value.{name}.ToString(System.Globalization.CultureInfo.InvariantCulture) + \"U\", null, 0") +
                    $", \"{headerSource}\", {fieldLine})");
            }
            code.AppendLine("}");
            projector.AppendLine("        return\n        [").Append(string.Join(",\n", rows))
                .AppendLine("\n        ];\n    }");
            foreach (var (name, macros) in choices)
            {
                var choice = family + name + "Choice";
                code.Append("public sealed class ").Append(choice).AppendLine("\n{")
                    .Append("    private ").Append(choice)
                    .AppendLine("(string macro, string source, int line) => (Macro, Source, Line) = (macro, source, line);")
                    .AppendLine("    internal string Macro { get; }")
                    .AppendLine("    internal string Source { get; }")
                    .AppendLine("    internal int Line { get; }");
                foreach (var (macro, macroSource, line) in macros)
                    code.Append("    public static ").Append(choice).Append(' ').Append(macro)
                        .Append(" { get; } = new(\"").Append(macro).Append("\", \"")
                        .Append(macroSource).Append("\", ").Append(line).AppendLine(");");
                code.AppendLine("}");
            }
        }
        code.Append(projector).AppendLine("}");
        return code.ToString();
    }

    private static Dictionary<string, (string Macro, string Source, int Line)[]> ParseGroups(
        IEnumerable<(string Name, string Text)> sources, HashSet<string> active)
    {
        var result = new Dictionary<string, (string, string, int)[]>(StringComparer.Ordinal);
        foreach (var (name, source) in sources)
        foreach (Match match in Regex.Matches(source, @"@defgroup\s+(?<group>[A-Za-z_]\w*)"))
        {
            var start = source.IndexOf("@{", match.Index + match.Length, StringComparison.Ordinal);
            var next = source.IndexOf("@defgroup", match.Index + match.Length, StringComparison.Ordinal);
            if (start < 0 || next >= 0 && next < start) continue;
            var end = source.IndexOf("@}", start + 2, StringComparison.Ordinal);
            if (end < 0 || next >= 0 && next < end) continue;
            var macros = Regex.Matches(source[(start + 2)..end],
                @"^\s*#define\s+([A-Za-z_]\w*)\s+", RegexOptions.Multiline)
                .Where(m => active.Contains(m.Groups[1].Value))
                .Select(m => (m.Groups[1].Value, $"hal/STM32H7xx_HAL_Driver/Inc/{name}",
                    Line(source, start + 2 + m.Index))).ToArray();
            if (macros.Length == 0) continue;
            if (!result.TryAdd(match.Groups["group"].Value, macros))
                throw Bad($"duplicate active group {match.Groups["group"].Value}");
        }
        return result;
    }

    private static string Preprocess(string compiler, string inc, string cmsis, string partDefine, string unit, bool macros)
    {
        var start = new ProcessStartInfo(compiler)
        {
            RedirectStandardInput = true, RedirectStandardOutput = true,
            RedirectStandardError = true, UseShellExecute = false
        };
        foreach (var arg in new[] { "-E", macros ? "-dM" : "-P", "-x", "c", "-",
                     "-D" + partDefine, "-I" + inc,
                     "-I" + Path.Combine(cmsis, "Device", "ST", "STM32H7xx", "Include"),
                     "-I" + Path.Combine(cmsis, "Core", "Include") })
            start.ArgumentList.Add(arg);
        using var child = Process.Start(start) ?? throw Bad("cannot start target preprocessor");
        child.StandardInput.Write(unit);
        child.StandardInput.Close();
        var output = child.StandardOutput.ReadToEnd();
        var error = child.StandardError.ReadToEnd();
        child.WaitForExit();
        if (child.ExitCode != 0) throw Bad("target preprocessor failed: " + error);
        return output;
    }

    private static int Line(string source, int index) => 1 + source.AsSpan(0, index).Count('\n');
    private static InvalidDataException Bad(string message) => new("OSCFG_SCHEMA_VERSION: " + message);
}
