using System.Globalization;
using System.Runtime.CompilerServices;
using CSConfig.Hardware;
using CSConfig.NuttX.Families.Usb;
using ST.STM32.STM32H7.STM32H723;

namespace ST.STM32.STM32H7.Host;

public sealed class Stm32H7ClockPlanAdapter : IClockPlan
{
    private const string VariantHeader = "<arch/chip/stm32h7_variant.h>";
    private const string HalRccHeader = "<stm32h7xx_hal_rcc.h>";
    private const string HalPwrExHeader = "<stm32h7xx_hal_pwr_ex.h>";

    private static readonly CType ClockConfigType = new("stm32h7_clock_config_t", VariantHeader);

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
             (h723.SystemSource == SystemClockSource.Pll1P && (h723.Pll1M == 0 || h723.Pll1P == 0 || h723.Pll1Q is 0u)) ||
             ((h723.SdmmcSource == SdmmcClockSource.Pll2R || h723.FmcSource == FmcClockSource.Pll2R) && (h723.Pll2M == 0 || h723.Pll2R == 0)) ||
             (h723.UsbSource == UsbClockSource.Pll3Q && (h723.Pll3M == 0 || h723.Pll3P == 0 || h723.Pll3Q == 0 || h723.Pll3R == 0))));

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

    public CValue Config => BuildClockStruct(ResolveMuxFlags(devices: [], enforceConsistency: false));

    public CObjectDecl? BuildFirmwareObject(IReadOnlyList<IDeviceNode> firmwareDevices)
    {
        ArgumentNullException.ThrowIfNull(firmwareDevices);
        if (HasZeroDivider())
            return null;

        Plan.Validate();
        uint muxFlags = ResolveMuxFlags(firmwareDevices, enforceConsistency: true);
        return new CObjectDecl("g_stm32h7_clock_config", BuildClockStruct(muxFlags));
    }

    internal void ValidateCompatibleFirmwareDevices(
        IReadOnlyList<IDeviceNode> mainDevices,
        IReadOnlyList<IDeviceNode> allFirmwareDevices,
        IReadOnlyList<DriverSupport>? alsoSupport = null)
    {
        ArgumentNullException.ThrowIfNull(mainDevices);
        ArgumentNullException.ThrowIfNull(allFirmwareDevices);

        bool zeroDiv = HasZeroDivider();
        var (usart16910Mux, usart234578Mux, lpuart1Mux) = ResolveEffectiveMuxes(mainDevices, enforceConsistency: true);
        foreach (var dev in allFirmwareDevices)
        {
            if (dev is Stm32H7FmcSdramNode sdram)
            {
                if (!zeroDiv)
                {
                    uint fwFmcHz = Plan.FmcKernelHz(sdram.Instance);
                    if (fwFmcHz == 0u)
                    {
                        throw new InvalidDataException(
                            $"{FormatDeviceLoc(sdram.Source)} OSCFG_CLOCK_CONFLICT: FMC SDRAM '{sdram.Name}' requires a non-zero firmware FMC kernel clock, got 0 Hz.");
                    }
                    uint devFmcHz = sdram.Clock.HasZeroDivider() ? fwFmcHz : sdram.Clock.Plan.FmcKernelHz(sdram.Instance);
                    if (devFmcHz != fwFmcHz)
                    {
                        throw new InvalidDataException(
                            $"{FormatDeviceLoc(sdram.Source)} OSCFG_CLOCK_CONFLICT: FMC SDRAM '{sdram.Name}' expects FMC kernel clock {devFmcHz} Hz, which conflicts with firmware FMC clock {fwFmcHz} Hz compiled from the main board.");
                    }
                }
                continue;
            }

            if (dev is Stm32H7SdmmcNode sdmmc)
            {
                if (!zeroDiv)
                {
                    uint fwSdmmcHz = Plan.SdmmcKernelHz(sdmmc.Instance);
                    if (fwSdmmcHz == 0u)
                    {
                        throw new InvalidDataException(
                            $"{FormatDeviceLoc(sdmmc.Source)} OSCFG_CLOCK_CONFLICT: SDMMC '{sdmmc.Name}' ({sdmmc.Instance.Name}) requires an enabled firmware SDMMC kernel clock (SdmmcSource = Pll1Q or Pll2R), got 0 Hz.");
                    }
                    uint devSdmmcHz = sdmmc.Clock.HasZeroDivider() ? fwSdmmcHz : sdmmc.Clock.Plan.SdmmcKernelHz(sdmmc.Instance);
                    if (devSdmmcHz != fwSdmmcHz)
                    {
                        throw new InvalidDataException(
                            $"{FormatDeviceLoc(sdmmc.Source)} OSCFG_CLOCK_CONFLICT: SDMMC '{sdmmc.Name}' ({sdmmc.Instance.Name}) expects kernel clock {devSdmmcHz} Hz, which conflicts with firmware SDMMC clock {fwSdmmcHz} Hz compiled from the main board.");
                    }
                }
                continue;
            }

            if (dev is Stm32H7UsbDevNode usb)
            {
                if (!zeroDiv && usb.Phy == UsbPhyKind.EmbeddedFs)
                {
                    uint fwUsbHz = Plan.UsbKernelHz(usb.Instance);
                    if (!H723ClockPlan.IsUsbHzInRange(fwUsbHz))
                    {
                        throw new InvalidDataException(
                            $"{FormatDeviceLoc(usb.Source)} OSCFG_CLOCK_CONFLICT: USB '{usb.Name}' ({usb.Instance.Name}) Embedded FS PHY requires a firmware 48 MHz +/- 0.25% USB clock (UsbSource = Hsi48, Pll3Q, or Pll1Q), got {fwUsbHz} Hz.");
                    }
                    uint devUsbHz = usb.Clock.HasZeroDivider() ? fwUsbHz : usb.Clock.Plan.UsbKernelHz(usb.Instance);
                    if (devUsbHz != fwUsbHz)
                    {
                        throw new InvalidDataException(
                            $"{FormatDeviceLoc(usb.Source)} OSCFG_CLOCK_CONFLICT: USB '{usb.Name}' ({usb.Instance.Name}) expects kernel clock {devUsbHz} Hz, which conflicts with firmware USB clock {fwUsbHz} Hz compiled from the main board.");
                    }
                }
                continue;
            }

            if (dev is not Stm32H7UartNode uart)
                continue;

            string loc = FormatDeviceLoc(uart.Source);
            string inst = uart.Instance.Name;
            if (inst == "LPUART1")
            {
                if (uart.KernelSource != lpuart1Mux)
                {
                    throw new InvalidDataException(
                        $"{loc} OSCFG_CLOCK_CONFLICT: UART '{uart.Name}' ({inst}) selects kernel clock '{uart.KernelSource}', which conflicts with firmware LPUART1 mux '{lpuart1Mux}' compiled from the main board.");
                }
            }
            else if (inst is "USART1" or "USART6" or "UART9" or "USART10")
            {
                if (uart.KernelSource != usart16910Mux)
                {
                    throw new InvalidDataException(
                        $"{loc} OSCFG_CLOCK_CONFLICT: UART '{uart.Name}' ({inst}) selects kernel clock '{uart.KernelSource}', which conflicts with firmware Usart16910 mux '{usart16910Mux}' compiled from the main board.");
                }
            }
            else
            {
                if (uart.KernelSource != usart234578Mux)
                {
                    throw new InvalidDataException(
                        $"{loc} OSCFG_CLOCK_CONFLICT: UART '{uart.Name}' ({inst}) selects kernel clock '{uart.KernelSource}', which conflicts with firmware Usart234578 mux '{usart234578Mux}' compiled from the main board.");
                }
            }
        }

        if (!zeroDiv && alsoSupport is not null)
        {
            bool hasAnyUsbDev = allFirmwareDevices.Any(d => d is Stm32H7UsbDevNode);
            bool hasOnlyUlpiUsbDev = hasAnyUsbDev &&
                allFirmwareDevices.OfType<Stm32H7UsbDevNode>().All(u => u.Phy == UsbPhyKind.ExternalUlpiHs);

            foreach (var sup in alsoSupport)
            {
                if (sup?.Driver?.ConfigSymbol == "STM32H7_SDMMC")
                {
                    uint fwSdmmcHz = Plan.SdmmcKerHz;
                    if (fwSdmmcHz == 0u)
                    {
                        throw new InvalidDataException(
                            $"{FormatDeviceLoc(Source)} OSCFG_CLOCK_CONFLICT: Firmware.AlsoSupport includes STM32H7_SDMMC, which requires an enabled firmware SDMMC kernel clock (SdmmcSource = Pll1Q or Pll2R), got 0 Hz.");
                    }
                }
                else if (sup?.Driver?.ConfigSymbol == "STM32H7_FMC_SDRAM")
                {
                    uint fwFmcHz = Plan.FmcKerHz;
                    if (fwFmcHz == 0u)
                    {
                        throw new InvalidDataException(
                            $"{FormatDeviceLoc(Source)} OSCFG_CLOCK_CONFLICT: Firmware.AlsoSupport includes STM32H7_FMC_SDRAM, which requires a non-zero firmware FMC kernel clock, got 0 Hz.");
                    }
                }
                else if (sup?.Driver?.ConfigSymbol == "STM32H7_USB_DEVICE" && !hasOnlyUlpiUsbDev)
                {
                    uint fwUsbHz = Plan.UsbKerHz;
                    if (!H723ClockPlan.IsUsbHzInRange(fwUsbHz))
                    {
                        throw new InvalidDataException(
                            $"{FormatDeviceLoc(Source)} OSCFG_CLOCK_CONFLICT: Firmware.AlsoSupport includes STM32H7_USB_DEVICE (FS capable), which requires a firmware 48 MHz +/- 0.25% USB clock (UsbSource = Hsi48, Pll3Q, or Pll1Q), got {fwUsbHz} Hz.");
                    }
                }
            }
        }
    }

    private CStruct BuildClockStruct(uint muxFlags)
    {
        bool zeroDivider = HasZeroDivider();
        uint cpuHz = 0u;
        uint hclkHz = 0u;
        uint cpuDiv = Plan is H723ClockPlan h7Div ? h7Div.CpuDivider : 1u;
        uint ahbDiv = Plan is H723ClockPlan h7Ahb ? h7Ahb.AhbDivider : 1u;
        uint pllM = 0u;
        uint pllN = 0u;
        uint pllP = 0u;
        uint pll1Q = 0u;
        uint pll2M = Plan is H723ClockPlan h7P2M ? h7P2M.Pll2M : 0u;
        uint pll2N = Plan is H723ClockPlan h7P2N ? h7P2N.Pll2N : 0u;
        uint pll2R = Plan is H723ClockPlan h7P2R ? h7P2R.Pll2R : 0u;
        uint pll3M = Plan is H723ClockPlan h7P3M ? h7P3M.Pll3M : 0u;
        uint pll3N = Plan is H723ClockPlan h7P3N ? h7P3N.Pll3N : 0u;
        uint pll3P = Plan is H723ClockPlan h7P3P ? h7P3P.Pll3P : 0u;
        uint pll3Q = Plan is H723ClockPlan h7P3Q ? h7P3Q.Pll3Q : 0u;
        uint pll3R = Plan is H723ClockPlan h7P3R ? h7P3R.Pll3R : 0u;
        SdmmcClockSource sdmmcSrc = Plan is H723ClockPlan h7Sd && Enum.IsDefined(h7Sd.SdmmcSource)
            ? h7Sd.SdmmcSource
            : SdmmcClockSource.None;
        UsbClockSource usbSrc = Plan is H723ClockPlan h7Usb && Enum.IsDefined(h7Usb.UsbSource)
            ? h7Usb.UsbSource
            : UsbClockSource.None;
        FmcClockSource fmcSrc = Plan is H723ClockPlan h7Fmc && Enum.IsDefined(h7Fmc.FmcSource)
            ? h7Fmc.FmcSource
            : FmcClockSource.D1Hclk;
        bool usbCrsSync = Plan.UsbCrsSync;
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
                if (Plan is H723ClockPlan h7Q && h7Q.SystemSource == SystemClockSource.Pll1P)
                    pll1Q = h7Q.EffectivePll1Q;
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

        CIdent sdmmcSrcVal = sdmmcSrc switch
        {
            SdmmcClockSource.Pll1Q => new CIdent("STM32H7_SDMMC_CLK_PLL1Q", VariantHeader, 1UL, CIntKind.U32),
            SdmmcClockSource.Pll2R => new CIdent("STM32H7_SDMMC_CLK_PLL2R", VariantHeader, 2UL, CIntKind.U32),
            _ => new CIdent("STM32H7_SDMMC_CLK_NONE", VariantHeader, 0UL, CIntKind.U32)
        };

        CIdent usbSrcVal = usbSrc switch
        {
            UsbClockSource.Pll3Q => new CIdent("STM32H7_USB_CLK_PLL3Q", VariantHeader, 1UL, CIntKind.U32),
            UsbClockSource.Hsi48 => new CIdent("STM32H7_USB_CLK_HSI48", VariantHeader, 2UL, CIntKind.U32),
            UsbClockSource.Pll1Q => new CIdent("STM32H7_USB_CLK_PLL1Q", VariantHeader, 3UL, CIntKind.U32),
            _ => new CIdent("STM32H7_USB_CLK_NONE", VariantHeader, 0UL, CIntKind.U32)
        };

        CIdent fmcSrcVal = fmcSrc switch
        {
            FmcClockSource.Pll1Q => new CIdent("STM32H7_FMC_CLK_PLL1Q", VariantHeader, 1UL, CIntKind.U32),
            FmcClockSource.Pll2R => new CIdent("STM32H7_FMC_CLK_PLL2R", VariantHeader, 2UL, CIntKind.U32),
            FmcClockSource.Clkp => new CIdent("STM32H7_FMC_CLK_CLKP", VariantHeader, 3UL, CIntKind.U32),
            _ => new CIdent("STM32H7_FMC_CLK_D1HCLK", VariantHeader, 0UL, CIntKind.U32)
        };

        CValue muxVal = muxFlags switch
        {
            0u => new CIdent("STM32H7_CLOCK_MUX_NONE", VariantHeader, 0UL, CIntKind.U32),
            1u => new CIdent("STM32H7_CLOCK_MUX_USART16910_HSI", VariantHeader, 1UL, CIntKind.U32),
            2u => new CIdent("STM32H7_CLOCK_MUX_USART234578_HSI", VariantHeader, 2UL, CIntKind.U32),
            4u => new CIdent("STM32H7_CLOCK_MUX_LPUART1_HSI", VariantHeader, 4UL, CIntKind.U32),
            _ => new CInt(muxFlags, CIntKind.Hex32)
        };

        return new CStruct(
            ClockConfigType,
            [
                new CField("hse_hz", new CInt(Plan.HseCrystalHz, CIntKind.U32)),
                new CField("cpu_hz", new CInt(cpuHz, CIntKind.U32)),
                new CField("hclk_hz", new CInt(hclkHz, CIntKind.U32)),
                new CField("cpu_divider", new CInt(cpuDiv, CIntKind.U32)),
                new CField("ahb_divider", new CInt(ahbDiv, CIntKind.U32)),
                new CField("apb1_divider", new CInt(Plan.Apb1Divider, CIntKind.U32)),
                new CField("apb2_divider", new CInt(Plan.Apb2Divider, CIntKind.U32)),
                new CField("apb3_divider", new CInt(Plan.Apb3Divider, CIntKind.U32)),
                new CField("apb4_divider", new CInt(Plan.Apb4Divider, CIntKind.U32)),
                new CField("pll1_m", new CInt(pllM, CIntKind.U32)),
                new CField("pll1_n", new CInt(pllN, CIntKind.U32)),
                new CField("pll1_p", new CInt(pllP, CIntKind.U32)),
                new CField("pll1_q", new CInt(pll1Q, CIntKind.U32)),
                new CField("pll2_m", new CInt(pll2M, CIntKind.U32)),
                new CField("pll2_n", new CInt(pll2N, CIntKind.U32)),
                new CField("pll2_r", new CInt(pll2R, CIntKind.U32)),
                new CField("pll3_m", new CInt(pll3M, CIntKind.U32)),
                new CField("pll3_n", new CInt(pll3N, CIntKind.U32)),
                new CField("pll3_p", new CInt(pll3P, CIntKind.U32)),
                new CField("pll3_q", new CInt(pll3Q, CIntKind.U32)),
                new CField("pll3_r", new CInt(pll3R, CIntKind.U32)),
                new CField("pll_source", new CIdent(pllSrcMacro, HalRccHeader, pllSrcVal, CIntKind.U32)),
                new CField("sysclk_source", new CIdent(sysSrcMacro, HalRccHeader, sysSrcVal, CIntKind.U32)),
                new CField("sdmmc_source", sdmmcSrcVal),
                new CField("usb_source", usbSrcVal),
                new CField("fmc_source", fmcSrcVal),
                new CField("vos_scale", new CIdent(vosMacro, HalPwrExHeader, vosVal, CIntKind.U32)),
                new CField("mux_flags", muxVal),
                new CField("usb_crs_sync", new CBool(usbCrsSync)),
            ]);
    }

    private uint ResolveMuxFlags(IReadOnlyList<IDeviceNode> devices, bool enforceConsistency)
    {
        var (usart16910Src, usart234578Src, lpuart1Src) = ResolveEffectiveMuxes(devices, enforceConsistency);
        return (usart16910Src == UartClockSource.Hsi ? 1u : 0u) |
               (usart234578Src == UartClockSource.Hsi ? 2u : 0u) |
               (lpuart1Src == UartClockSource.Hsi ? 4u : 0u);
    }

    private (UartClockSource Usart16910, UartClockSource Usart234578, UartClockSource Lpuart1)
        ResolveEffectiveMuxes(IReadOnlyList<IDeviceNode> devices, bool enforceConsistency)
    {
        UartClockSource? usart16910Src = Plan is H723ClockPlan h7a ? h7a.Usart16910Source : null;
        UartClockSource? usart234578Src = Plan is H723ClockPlan h7b ? h7b.Usart234578Source : null;
        UartClockSource? lpuart1Src = Plan is H723ClockPlan h7c ? h7c.Lpuart1Source : null;

        foreach (var dev in devices)
        {
            if (dev is not Stm32H7UartNode uart)
                continue;

            string loc = FormatDeviceLoc(uart.Source);
            string inst = uart.Instance.Name;
            if (inst == "LPUART1")
            {
                if (lpuart1Src is { } prev && prev != uart.KernelSource)
                {
                    if (enforceConsistency)
                        throw new InvalidDataException($"{loc} OSCFG_CLOCK_CONFLICT: LPUART1 kernel clock sources conflict ('{prev}' vs '{uart.KernelSource}').");
                }
                else
                {
                    lpuart1Src = uart.KernelSource;
                }
            }
            else if (inst is "USART1" or "USART6" or "UART9" or "USART10")
            {
                if (usart16910Src is { } prev && prev != uart.KernelSource)
                {
                    if (enforceConsistency)
                        throw new InvalidDataException($"{loc} OSCFG_CLOCK_CONFLICT: UARTs sharing RCC mux Usart16910 must select the same kernel clock source ('{prev}' vs '{uart.KernelSource}').");
                }
                else
                {
                    usart16910Src = uart.KernelSource;
                }
            }
            else
            {
                if (usart234578Src is { } prev && prev != uart.KernelSource)
                {
                    if (enforceConsistency)
                        throw new InvalidDataException($"{loc} OSCFG_CLOCK_CONFLICT: UARTs sharing RCC mux Usart234578 must select the same kernel clock source ('{prev}' vs '{uart.KernelSource}').");
                }
                else
                {
                    usart234578Src = uart.KernelSource;
                }
            }
        }

        return (
            usart16910Src ?? UartClockSource.Pclk2,
            usart234578Src ?? UartClockSource.Pclk1,
            lpuart1Src ?? UartClockSource.Pclk1);
    }

    private string FormatDeviceLoc(SourceRef? devSrc)
    {
        var s = devSrc ?? Source;
        return s is { File.Length: > 0, Member.Length: > 0 } ? $"{s.File}:{s.Member}" : "board.cs:Clock";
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

        if (Plan is H723ClockPlan h723)
        {
            if (h723.Usart16910Source is { } u16)
            {
                ctx.CheckConsistentValue(
                    new ResourceKey("clock-mux", "Usart16910"),
                    u16.ToString(),
                    source,
                    ownerLabel: "Clock.Usart16910Source",
                    conflictCategory: "OSCFG_CLOCK_CONFLICT");
            }
            if (h723.Usart234578Source is { } u23)
            {
                ctx.CheckConsistentValue(
                    new ResourceKey("clock-mux", "Usart234578"),
                    u23.ToString(),
                    source,
                    ownerLabel: "Clock.Usart234578Source",
                    conflictCategory: "OSCFG_CLOCK_CONFLICT");
            }
            if (h723.Lpuart1Source is { } lp)
            {
                ctx.CheckConsistentValue(
                    new ResourceKey("clock-mux", "Lpuart1"),
                    lp.ToString(),
                    source,
                    ownerLabel: "Clock.Lpuart1Source",
                    conflictCategory: "OSCFG_CLOCK_CONFLICT");
            }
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
