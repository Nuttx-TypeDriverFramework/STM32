using System.Buffers.Binary;
using System.Globalization;
using System.Runtime.CompilerServices;
using CSConfig.Hardware;
using ST.STM32.STM32H7.STM32H723;

namespace ST.STM32.STM32H7.Host;

public sealed class Stm32H7ClockPlanAdapter : IClockPlan
{
    private const string VariantHeader = "<arch/chip/stm32h7_variant.h>";
    private const string HalRccHeader = "<stm32h7xx_hal_rcc.h>";
    private const string HalPwrExHeader = "<stm32h7xx_hal_pwr_ex.h>";
    private const uint EarlyClockMagic = 0x37484B43u; // "CKH7"
    private const uint EarlyClockVersion = 1u;

    private static readonly CType ClockConfigType = new("stm32h7_clock_plan_t", VariantHeader);

    public Stm32H7ClockPlan Plan { get; }
    public SourceRef? Source { get; }

    public Stm32H7ClockPlanAdapter(
        Stm32H7ClockPlan plan,
        SourceRef? source = null,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "")
    {
        ArgumentNullException.ThrowIfNull(plan);
        Plan = plan;
        Source = source ?? (!string.IsNullOrWhiteSpace(callerFile)
            ? new SourceRef(callerFile, string.IsNullOrWhiteSpace(callerMember) ? nameof(BoardDefinition.Clock) : callerMember)
            : null);
    }

    internal bool HasZeroDivider() =>
        Plan.Apb1Divider == 0 ||
        Plan.Apb2Divider == 0 ||
        Plan.Apb3Divider == 0 ||
        Plan.Apb4Divider == 0 ||
        (Plan is H723ClockPlan h723 &&
            (h723.CpuDivider == 0 ||
             h723.AhbDivider == 0 ||
             (h723.SystemSource == SystemClockSource.Pll1P && (h723.Pll1M == 0 || h723.Pll1P == 0))));

    internal static string StripOscfgPrefix(string message)
    {
        string current = message.TrimStart();
        while (current.StartsWith("OSCFG_", StringComparison.Ordinal))
        {
            int colon = current.IndexOf(':');
            if (colon <= 0)
                break;
            bool isTag = true;
            for (int i = 0; i < colon; i++)
            {
                char c = current[i];
                if (!(char.IsAsciiLetterUpper(c) || char.IsAsciiDigit(c) || c == '_'))
                {
                    isTag = false;
                    break;
                }
            }
            if (!isTag)
                break;
            current = current[(colon + 1)..].TrimStart();
        }
        return current;
    }

    public ulong SystemClockHz => HasZeroDivider() ? 0UL : Plan.CpuHz;

    public CValue Config
    {
        get
        {
            bool zeroDivider = HasZeroDivider();
            uint cpuHz = 0u;
            uint hclkHz = 0u;
            uint pllM = 0u;
            uint pllN = 0u;
            uint pllP = 0u;
            string pllSrcMacro = "RCC_PLLSOURCE_HSI";
            ulong pllSrcVal = 0UL;
            string sysSrcMacro = "RCC_SYSCLKSOURCE_HSI";
            ulong sysSrcVal = 0UL;
            string vosMacro = "PWR_REGULATOR_VOLTAGE_SCALE0";
            ulong vosVal = 0UL;

            if (!zeroDivider)
            {
                try
                {
                    cpuHz = Plan.CpuHz;
                    hclkHz = Plan.HclkHz;
                    var hal = Plan.HalFields([]);
                    if (hal.TryGetValue("PLLM", out var sM) && uint.TryParse(sM, NumberStyles.Integer, CultureInfo.InvariantCulture, out uint m))
                        pllM = m;
                    if (hal.TryGetValue("PLLN", out var sN) && uint.TryParse(sN, NumberStyles.Integer, CultureInfo.InvariantCulture, out uint n))
                        pllN = n;
                    if (hal.TryGetValue("PLLP", out var sP) && uint.TryParse(sP, NumberStyles.Integer, CultureInfo.InvariantCulture, out uint p))
                        pllP = p;
                    if (hal.TryGetValue("PLLSource", out var ps))
                    {
                        pllSrcMacro = ps;
                        pllSrcVal = MapPllSourceValue(ps);
                    }
                    if (hal.TryGetValue("SYSCLKSource", out var ss))
                    {
                        sysSrcMacro = ss;
                        sysSrcVal = MapSysclkSourceValue(ss);
                    }
                    if (hal.TryGetValue("VosScale", out var vs))
                    {
                        vosMacro = vs;
                        vosVal = MapVosScaleValue(vs);
                    }
                }
                catch (Exception ex) when (ex is InvalidDataException or DivideByZeroException)
                {
                    // Partial invalid clock plans still allow Validate(ctx, chip) to report OSCFG_CLOCK_CONFLICT cleanly.
                }
            }

            return new CStruct(
                ClockConfigType,
                [
                    new CField("hse_hz", new CInt(Plan.HseCrystalHz, CIntKind.U32)),
                    new CField("cpu_hz", new CInt(cpuHz, CIntKind.U32)),
                    new CField("hclk_hz", new CInt(hclkHz, CIntKind.U32)),
                    new CField("apb1_divider", new CInt(Plan.Apb1Divider, CIntKind.U32)),
                    new CField("apb2_divider", new CInt(Plan.Apb2Divider, CIntKind.U32)),
                    new CField("apb3_divider", new CInt(Plan.Apb3Divider, CIntKind.U32)),
                    new CField("apb4_divider", new CInt(Plan.Apb4Divider, CIntKind.U32)),
                    new CField("pll1_m", new CInt(pllM, CIntKind.U32)),
                    new CField("pll1_n", new CInt(pllN, CIntKind.U32)),
                    new CField("pll1_p", new CInt(pllP, CIntKind.U32)),
                    new CField("pll_source", new CIdent(pllSrcMacro, HalRccHeader, pllSrcVal, CIntKind.U32)),
                    new CField("sysclk_source", new CIdent(sysSrcMacro, HalRccHeader, sysSrcVal, CIntKind.U32)),
                    new CField("vos_scale", new CIdent(vosMacro, HalPwrExHeader, vosVal, CIntKind.U32)),
                ]);
        }
    }

    public byte[]? EncodeEarlyClockBlob() => EncodeEarlyClockBlob([]);

    public byte[]? EncodeEarlyClockBlob(IReadOnlyList<IDeviceNode> devices)
    {
        ArgumentNullException.ThrowIfNull(devices);
        if (HasZeroDivider())
            return null;

        try
        {
            Plan.Validate();
        }
        catch (InvalidDataException)
        {
            return null;
        }

        if (Plan is not H723ClockPlan h723)
            return null;

        UartClockSource? usart16910Src = null;
        UartClockSource? usart234578Src = null;
        UartClockSource? lpuart1Src = null;

        foreach (var dev in devices)
        {
            if (dev is not Stm32H7UartNode uart)
                continue;

            string inst = uart.Instance.Name;
            if (inst == "LPUART1")
            {
                if (lpuart1Src is { } prev && prev != uart.KernelSource)
                    throw new InvalidDataException("OSCFG_CLOCK_CONFLICT: LPUART1 kernel clock sources conflict.");
                lpuart1Src = uart.KernelSource;
            }
            else if (inst is "USART1" or "USART6" or "UART9" or "USART10")
            {
                if (usart16910Src is { } prev && prev != uart.KernelSource)
                    throw new InvalidDataException("OSCFG_CLOCK_CONFLICT: UARTs sharing RCC mux Usart16910 must select the same kernel clock source.");
                usart16910Src = uart.KernelSource;
            }
            else
            {
                if (usart234578Src is { } prev && prev != uart.KernelSource)
                    throw new InvalidDataException("OSCFG_CLOCK_CONFLICT: UARTs sharing RCC mux Usart234578 must select the same kernel clock source.");
                usart234578Src = uart.KernelSource;
            }
        }

        uint pllSrc = h723.Pll1Source == Pll1ClockSource.HseCrystal ? 2u : 0u;
        uint sysSrc = h723.SystemSource == SystemClockSource.Pll1P ? 3u : 0u;
        uint apbPacked =
            (h723.Apb1Divider & 0xFFu) |
            ((h723.Apb2Divider & 0xFFu) << 8) |
            ((h723.Apb3Divider & 0xFFu) << 16) |
            ((h723.Apb4Divider & 0xFFu) << 24);
        uint vosScale = 0u; // PWR_REGULATOR_VOLTAGE_SCALE0 on STM32H723
        uint muxFlags =
            (usart16910Src == UartClockSource.Hsi ? 1u : 0u) |
            (usart234578Src == UartClockSource.Hsi ? 2u : 0u) |
            (lpuart1Src == UartClockSource.Hsi ? 4u : 0u);

        byte[] blob = new byte[15 * 4];
        Span<byte> s = blob;
        BinaryPrimitives.WriteUInt32LittleEndian(s[0..4], EarlyClockMagic);
        BinaryPrimitives.WriteUInt32LittleEndian(s[4..8], EarlyClockVersion);
        BinaryPrimitives.WriteUInt32LittleEndian(s[8..12], h723.HseCrystalHz);
        BinaryPrimitives.WriteUInt32LittleEndian(s[12..16], pllSrc);
        BinaryPrimitives.WriteUInt32LittleEndian(s[16..20], h723.Pll1M);
        BinaryPrimitives.WriteUInt32LittleEndian(s[20..24], h723.Pll1N);
        BinaryPrimitives.WriteUInt32LittleEndian(s[24..28], h723.Pll1P);
        BinaryPrimitives.WriteUInt32LittleEndian(s[28..32], sysSrc);
        BinaryPrimitives.WriteUInt32LittleEndian(s[32..36], h723.CpuDivider);
        BinaryPrimitives.WriteUInt32LittleEndian(s[36..40], h723.AhbDivider);
        BinaryPrimitives.WriteUInt32LittleEndian(s[40..44], apbPacked);
        BinaryPrimitives.WriteUInt32LittleEndian(s[44..48], vosScale);
        BinaryPrimitives.WriteUInt32LittleEndian(s[48..52], h723.CpuHz);
        BinaryPrimitives.WriteUInt32LittleEndian(s[52..56], h723.HclkHz);
        BinaryPrimitives.WriteUInt32LittleEndian(s[56..60], muxFlags);
        return blob;
    }

    public void Validate(ValidationContext ctx, IChip chip)
    {
        ArgumentNullException.ThrowIfNull(ctx);
        ArgumentNullException.ThrowIfNull(chip);

        var source = Source is { File.Length: > 0, Member.Length: > 0 }
            ? Source
            : new SourceRef("board.cs", nameof(BoardDefinition.Clock));
        if (chip is not PartSelection part)
        {
            ctx.Error(source, "OSCFG_TOPOLOGY", $"Stm32H7ClockPlan requires an STM32H7 PartSelection chip, got '{chip.Name}'.");
            return;
        }

        if (part.Errata.Count != 0)
        {
            ctx.Error(source, "OSCFG_TOPOLOGY",
                $"Unsupported startup errata for {part.NuttxPart}: {string.Join(", ", part.Errata)}.");
        }

        bool reportedClockError = false;
        try
        {
            Plan.Validate();
        }
        catch (InvalidDataException ex)
        {
            reportedClockError = true;
            ctx.Error(source, "OSCFG_CLOCK_CONFLICT", StripOscfgPrefix(ex.Message));
        }

        if (!reportedClockError && HasZeroDivider())
        {
            ctx.Error(source, "OSCFG_CLOCK_CONFLICT", "Clock plan contains a zero divider.");
        }
    }

    private static ulong MapPllSourceValue(string macro) => macro switch
    {
        "RCC_PLLSOURCE_HSE" => 2UL,
        "RCC_PLLSOURCE_HSI" => 0UL,
        _ => 0UL
    };

    private static ulong MapSysclkSourceValue(string macro) => macro switch
    {
        "RCC_SYSCLKSOURCE_PLLCLK" => 3UL,
        "RCC_SYSCLKSOURCE_HSI" => 0UL,
        _ => 0UL
    };

    private static ulong MapVosScaleValue(string macro) => macro switch
    {
        "PWR_REGULATOR_VOLTAGE_SCALE0" => 0UL,
        "PWR_REGULATOR_VOLTAGE_SCALE1" => 49152UL,
        "PWR_REGULATOR_VOLTAGE_SCALE2" => 32768UL,
        "PWR_REGULATOR_VOLTAGE_SCALE3" => 16384UL,
        _ => 0UL
    };
}

public static class Stm32H7Clock
{
    public static Stm32H7ClockPlanAdapter From(
        Stm32H7ClockPlan plan,
        [CallerFilePath] string callerFile = "",
        [CallerMemberName] string callerMember = "") =>
        new(
            plan,
            string.IsNullOrWhiteSpace(callerFile)
                ? null
                : new SourceRef(callerFile, string.IsNullOrWhiteSpace(callerMember) ? nameof(BoardDefinition.Clock) : callerMember));
}
