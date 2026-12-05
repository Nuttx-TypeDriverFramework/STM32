using System.Globalization;

namespace ST.STM32.STM32H7.STM32H723;

public sealed class H723ClockPlan : Stm32H7ClockPlan
{
    public const uint HsiHz = 64_000_000;
    public const uint CsiHz = 4_000_000;
    public const uint Hsi48Hz = 48_000_000;
    public const uint UsbTargetHz = 48_000_000;
    public const uint UsbDeviceMinHz = 47_880_000;  // 48 MHz - 0.25%
    public const uint UsbDeviceMaxHz = 48_120_000;  // 48 MHz + 0.25%
    public const uint UsbHostMinHz = 47_976_000;    // 48 MHz - 500 ppm
    public const uint UsbHostMaxHz = 48_024_000;    // 48 MHz + 500 ppm
    public const uint MaxAdcKernelHz = 100_000_000; // f_ADC <= 50 MHz after async /2 prescaler
    public const uint MaxFdcanKernelHz = 100_000_000; // DS13313 FDCAN kernel clock ceiling <= 100 MHz

    public override required uint HseCrystalHz { get; init; }
    public required Pll1ClockSource Pll1Source { get; init; }
    public required uint Pll1M { get; init; }
    public required uint Pll1N { get; init; }
    public required uint Pll1P { get; init; }
    public uint? Pll1Q { get; init; }
    public required SystemClockSource SystemSource { get; init; }
    public required uint CpuDivider { get; init; }
    public required uint AhbDivider { get; init; }
    public override required uint Apb1Divider { get; init; }
    public override required uint Apb2Divider { get; init; }
    public override required uint Apb3Divider { get; init; }
    public override required uint Apb4Divider { get; init; }
    public UartClockSource? Usart16910Source { get; init; }
    public UartClockSource? Usart234578Source { get; init; }
    public UartClockSource? Lpuart1Source { get; init; }
    public uint Pll2M { get; init; }
    public uint Pll2N { get; init; }
    public uint? Pll2P { get; init; }
    public uint? Pll2Q { get; init; }
    public uint Pll2R { get; init; }
    public SdmmcClockSource SdmmcSource { get; init; } = SdmmcClockSource.None;
    public uint Pll3M { get; init; }
    public uint Pll3N { get; init; }
    public uint Pll3P { get; init; }
    public uint Pll3Q { get; init; }
    public uint Pll3R { get; init; }
    public UsbClockSource UsbSource { get; init; } = UsbClockSource.None;
    public override FmcClockSource FmcSource { get; init; } = FmcClockSource.D1Hclk;
    public override OspiClockSource OspiSource { get; init; } = OspiClockSource.D1Hclk;
    public override I2c1235ClockSource I2c1235Source { get; init; } = I2c1235ClockSource.D2Pclk1;
    public override I2c4ClockSource I2c4Source { get; init; } = I2c4ClockSource.D3Pclk1;
    public override AdcClockSource AdcSource { get; init; } = AdcClockSource.None;
    public override FdcanClockSource FdcanSource { get; init; } = FdcanClockSource.None;
    public bool HasLseCrystal { get; init; }
    public bool UsbHostClockRequired { get; init; }

    private bool UsesPll2R => SdmmcSource == SdmmcClockSource.Pll2R || FmcSource == FmcClockSource.Pll2R || OspiSource == OspiClockSource.Pll2R;
    internal bool UsesPll2 => UsesPll2R || Pll2P.HasValue || Pll2Q.HasValue || AdcSource == AdcClockSource.Pll2P || FdcanSource == FdcanClockSource.Pll2Q;
    private bool UsesPll3R => I2c1235Source == I2c1235ClockSource.Pll3R || I2c4Source == I2c4ClockSource.Pll3R || AdcSource == AdcClockSource.Pll3R;
    internal bool UsesPll3 => UsbSource == UsbClockSource.Pll3Q || UsesPll3R;

    public override uint CpuHz => SystemHz / CpuDivider;
    public override uint HclkHz => CpuHz / AhbDivider;
    public uint Pclk1Hz => HclkHz / Apb1Divider;
    public uint Pclk2Hz => HclkHz / Apb2Divider;
    public uint Pclk3Hz => HclkHz / Apb3Divider;
    public uint Pclk4Hz => HclkHz / Apb4Divider;
    public override uint TimApb1KernelHz => Apb1Divider == 1u ? Pclk1Hz : Pclk1Hz * 2u;
    public override uint TimApb2KernelHz => Apb2Divider == 1u ? Pclk2Hz : Pclk2Hz * 2u;
    public uint EffectivePll1Q => Pll1Q ?? Math.Clamp((uint)((VcoHz + 199_999_999UL) / 200_000_000UL), 4u, 128u);
    public uint Pll1QHz => SystemSource == SystemClockSource.Hsi || EffectivePll1Q == 0u ? 0u : (uint)(VcoHz / EffectivePll1Q);
    public override uint Pll2PHz => Pll2P is not { } p || p == 0u || Pll2M == 0u ? 0u : (uint)(Pll2VcoHz / p);
    public override uint Pll2QHz => Pll2Q is not { } q || q == 0u || Pll2M == 0u ? 0u : (uint)(Pll2VcoHz / q);
    public uint Pll2RHz => !UsesPll2R || Pll2M == 0 || Pll2R == 0 ? 0u : (uint)(Pll2VcoHz / Pll2R);
    public uint Pll3QHz => UsbSource != UsbClockSource.Pll3Q || Pll3M == 0 || Pll3Q == 0 ? 0u : (uint)(Pll3VcoHz / Pll3Q);
    public uint Pll3RHz => !UsesPll3R || Pll3M == 0 || Pll3R == 0 ? 0u : (uint)(Pll3VcoHz / Pll3R);
    public override uint I2c1235KerHz => I2c1235Source switch
    {
        I2c1235ClockSource.D2Pclk1 => Pclk1Hz,
        I2c1235ClockSource.Pll3R => Pll3RHz,
        I2c1235ClockSource.Hsi => HsiHz,
        I2c1235ClockSource.Csi => CsiHz,
        _ => 0u
    };
    public override uint I2c4KerHz => I2c4Source switch
    {
        I2c4ClockSource.D3Pclk1 => Pclk4Hz,
        I2c4ClockSource.Pll3R => Pll3RHz,
        I2c4ClockSource.Hsi => HsiHz,
        I2c4ClockSource.Csi => CsiHz,
        _ => 0u
    };
    public override uint SdmmcKerHz => SdmmcSource switch
    {
        SdmmcClockSource.Pll1Q => Pll1QHz,
        SdmmcClockSource.Pll2R => Pll2RHz,
        _ => 0u
    };
    public override uint UsbKerHz => UsbSource switch
    {
        UsbClockSource.Hsi48 => Hsi48Hz,
        UsbClockSource.Pll3Q => Pll3QHz,
        UsbClockSource.Pll1Q => Pll1QHz,
        _ => 0u
    };
    public override uint FmcKerHz => FmcSource switch
    {
        FmcClockSource.D1Hclk => HclkHz,
        FmcClockSource.Pll1Q => Pll1QHz,
        FmcClockSource.Pll2R => Pll2RHz,
        FmcClockSource.Clkp => HsiHz,
        _ => 0u
    };
    public override uint OspiKerHz => OspiSource switch
    {
        OspiClockSource.D1Hclk => HclkHz,
        OspiClockSource.Pll1Q => Pll1QHz,
        OspiClockSource.Pll2R => Pll2RHz,
        OspiClockSource.Clkp => HsiHz,
        _ => 0u
    };
    public override uint AdcKerHz => AdcSource switch
    {
        AdcClockSource.Pll2P => Pll2PHz,
        AdcClockSource.Pll3R => Pll3RHz,
        AdcClockSource.Clkp => HsiHz,
        _ => 0u
    };
    public override uint FdcanKerHz => FdcanSource switch
    {
        FdcanClockSource.Hse => HseCrystalHz,
        FdcanClockSource.Pll1Q => Pll1QHz,
        FdcanClockSource.Pll2Q => Pll2QHz,
        _ => 0u
    };
    public override bool UsbCrsSync => UsbSource == UsbClockSource.Hsi48;
    private uint PllSourceHz => Pll1Source == Pll1ClockSource.HseCrystal ? HseCrystalHz : HsiHz;
    private ulong VcoHz => Pll1M == 0 ? 0UL : (ulong)(PllSourceHz / Pll1M) * Pll1N;
    private ulong Pll2VcoHz => Pll2M == 0 ? 0UL : (ulong)(PllSourceHz / Pll2M) * Pll2N;
    private ulong Pll3VcoHz => Pll3M == 0 ? 0UL : (ulong)(PllSourceHz / Pll3M) * Pll3N;
    private uint SystemHz => SystemSource == SystemClockSource.Hsi ? HsiHz : (uint)(VcoHz / Pll1P);

    public static bool IsUsbClockInRange(ulong vcoHz, uint divider, bool hostMode)
    {
        if (divider == 0u)
            return false;
        ulong minHz = hostMode ? UsbHostMinHz : UsbDeviceMinHz;
        ulong maxHz = hostMode ? UsbHostMaxHz : UsbDeviceMaxHz;
        return vcoHz >= minHz * divider && vcoHz <= maxHz * divider;
    }

    public static bool IsUsbHzInRange(uint hz, bool hostMode = false) =>
        hostMode
            ? hz is >= UsbHostMinHz and <= UsbHostMaxHz
            : hz is >= UsbDeviceMinHz and <= UsbDeviceMaxHz;

    public override void Validate()
    {
        static bool CoreDivider(uint divider) => divider is 1 or 2 or 4 or 8 or 16 or 64 or 128 or 256 or 512;
        if (!Enum.IsDefined(Pll1Source) || !Enum.IsDefined(SystemSource) ||
            !Enum.IsDefined(SdmmcSource) || !Enum.IsDefined(UsbSource) ||
            !Enum.IsDefined(FmcSource) || !Enum.IsDefined(OspiSource) ||
            !Enum.IsDefined(I2c1235Source) ||
            !Enum.IsDefined(I2c4Source) || !Enum.IsDefined(AdcSource) ||
            !Enum.IsDefined(FdcanSource))
            throw new InvalidDataException("OSCFG_CLOCK: invalid H723 clock source enum");
        if (SystemSource == SystemClockSource.Pll1P)
        {
            if ((Pll1Source == Pll1ClockSource.HseCrystal && HseCrystalHz == 0) ||
                Pll1M is < 1 or > 63 || Pll1N is < 4 or > 512 ||
                Pll1P is < 1 or > 128 || (Pll1P != 1 && Pll1P % 2 != 0) ||
                PllSourceHz % Pll1M != 0 || PllSourceHz / Pll1M is < 2_000_000 or >= 4_000_000 ||
                VcoHz is < 192_000_000 or > 836_000_000 || VcoHz % Pll1P != 0 ||
                VcoHz / Pll1P > 550_000_000)
                throw new InvalidDataException("OSCFG_CLOCK: PLL1 requires a 2 to <4 MHz input, wide VCO, and legal H723 PLL1P output");
        }
        if (Pll1Q is { } explicitPll1Q)
        {
            if (SystemSource != SystemClockSource.Pll1P)
                throw new InvalidDataException("OSCFG_CLOCK: explicit Pll1Q requires SystemSource=Pll1P");
            if (explicitPll1Q is < 1 or > 128)
                throw new InvalidDataException("OSCFG_CLOCK: Pll1Q divider must be within 1..128");
            if ((VcoHz + explicitPll1Q - 1UL) / explicitPll1Q > 200_000_000UL || Pll1QHz == 0u)
                throw new InvalidDataException("OSCFG_CLOCK: explicit PLL1Q output exceeds 200 MHz peripheral ceiling");
        }
        if (SdmmcSource == SdmmcClockSource.Pll1Q)
        {
            if (SystemSource != SystemClockSource.Pll1P || Pll1QHz == 0 || Pll1QHz > 200_000_000u)
                throw new InvalidDataException("OSCFG_CLOCK: SdmmcSource=Pll1Q requires SystemSource=Pll1P and PLL1Q <= 200 MHz");
        }
        if (FmcSource == FmcClockSource.Pll1Q)
        {
            if (SystemSource != SystemClockSource.Pll1P || Pll1QHz == 0 || Pll1QHz > 275_000_000u)
                throw new InvalidDataException("OSCFG_CLOCK: FmcSource=Pll1Q requires SystemSource=Pll1P and PLL1Q <= 275 MHz");
        }
        if (OspiSource == OspiClockSource.Pll1Q)
        {
            if (SystemSource != SystemClockSource.Pll1P || Pll1QHz == 0 || Pll1QHz > 275_000_000u)
                throw new InvalidDataException("OSCFG_CLOCK: OspiSource=Pll1Q requires SystemSource=Pll1P and PLL1Q <= 275 MHz");
        }
        if (FdcanSource == FdcanClockSource.Hse)
        {
            if (HseCrystalHz == 0u || HseCrystalHz > MaxFdcanKernelHz)
                throw new InvalidDataException($"OSCFG_CLOCK: FdcanSource=Hse requires 0 < HseCrystalHz <= 100 MHz (got {HseCrystalHz} Hz)");
        }
        else if (FdcanSource == FdcanClockSource.Pll1Q)
        {
            if (SystemSource != SystemClockSource.Pll1P || Pll1QHz == 0u || (VcoHz + EffectivePll1Q - 1UL) / EffectivePll1Q > MaxFdcanKernelHz)
                throw new InvalidDataException($"OSCFG_CLOCK: FdcanSource=Pll1Q requires SystemSource=Pll1P and PLL1Q <= 100 MHz (got {Pll1QHz} Hz)");
        }
        if (UsesPll2)
        {
            if ((Pll1Source == Pll1ClockSource.HseCrystal && HseCrystalHz == 0) ||
                Pll2M is < 1 or > 63 || Pll2N is < 4 or > 512 ||
                PllSourceHz % Pll2M != 0)
                throw new InvalidDataException("OSCFG_CLOCK: PLL2 requires valid shared PLL source and legal Pll2M (1..63), Pll2N (4..512) dividers");
            if (Pll2P is { } p2p && p2p is < 1 or > 128)
                throw new InvalidDataException("OSCFG_CLOCK: Pll2P divider must be within 1..128");
            if (AdcSource == AdcClockSource.Pll2P && !Pll2P.HasValue)
                throw new InvalidDataException("OSCFG_CLOCK: AdcSource=Pll2P requires a Pll2P divider (1..128)");
            if (Pll2Q is { } p2q && p2q is < 1 or > 128)
                throw new InvalidDataException("OSCFG_CLOCK: Pll2Q divider must be within 1..128");
            if (FdcanSource == FdcanClockSource.Pll2Q && !Pll2Q.HasValue)
                throw new InvalidDataException("OSCFG_CLOCK: FdcanSource=Pll2Q requires a Pll2Q divider (1..128)");
            if (UsesPll2R && Pll2R is < 1 or > 128)
                throw new InvalidDataException("OSCFG_CLOCK: Pll2R divider must be within 1..128 when SdmmcSource=Pll2R, FmcSource=Pll2R, or OspiSource=Pll2R");
            if (!UsesPll2R && Pll2R != 0 && Pll2R > 128)
                throw new InvalidDataException("OSCFG_CLOCK: Pll2R divider must be within 1..128");
            uint pll2InHz = PllSourceHz / Pll2M;
            if (pll2InHz is < 1_000_000u or > 16_000_000u)
                throw new InvalidDataException("OSCFG_CLOCK: PLL2 input reference frequency must be within 1..16 MHz");
            bool validVco = pll2InHz < 2_000_000u
                ? Pll2VcoHz is >= 150_000_000UL and <= 420_000_000UL
                : Pll2VcoHz is >= 192_000_000UL and <= 836_000_000UL;
            if (!validVco)
                throw new InvalidDataException("OSCFG_CLOCK: PLL2 VCO frequency out of H723 range");
            if (Pll2P is { } p2pCheck && ((Pll2VcoHz + p2pCheck - 1UL) / p2pCheck > 550_000_000UL || Pll2PHz == 0u))
                throw new InvalidDataException("OSCFG_CLOCK: PLL2P output exceeds 550 MHz H723 VOS0 ceiling");
            if (AdcSource == AdcClockSource.Pll2P && ((Pll2VcoHz + Pll2P!.Value - 1UL) / Pll2P.Value > MaxAdcKernelHz || Pll2PHz == 0u))
                throw new InvalidDataException($"OSCFG_CLOCK: PLL2P ({Pll2PHz} Hz) exceeds 100 MHz ADC kernel clock ceiling (f_ADC <= 50 MHz after async /2)");
            if (Pll2Q is { } p2qCheck && ((Pll2VcoHz + p2qCheck - 1UL) / p2qCheck > 550_000_000UL || Pll2QHz == 0u))
                throw new InvalidDataException("OSCFG_CLOCK: PLL2Q output exceeds 550 MHz H723 VOS0 ceiling");
            if (FdcanSource == FdcanClockSource.Pll2Q && ((Pll2VcoHz + Pll2Q!.Value - 1UL) / Pll2Q.Value > MaxFdcanKernelHz || Pll2QHz == 0u))
                throw new InvalidDataException($"OSCFG_CLOCK: PLL2Q ({Pll2QHz} Hz) exceeds 100 MHz FDCAN kernel clock ceiling");
            if (UsesPll2R)
            {
                ulong pll2rCeiling = SdmmcSource == SdmmcClockSource.Pll2R ? 200_000_000UL : 275_000_000UL;
                if ((Pll2VcoHz + Pll2R - 1UL) / Pll2R > pll2rCeiling || Pll2RHz == 0u)
                    throw new InvalidDataException($"OSCFG_CLOCK: PLL2R output exceeds {pll2rCeiling / 1_000_000UL} MHz limit");
            }
        }
        else if (Pll2M != 0 || Pll2N != 0 || Pll2R != 0)
        {
            throw new InvalidDataException("OSCFG_CLOCK: Pll2M/Pll2N/Pll2R must be 0 unless PLL2 is used (SdmmcSource=Pll2R, FmcSource=Pll2R, OspiSource=Pll2R, Pll2P, or Pll2Q)");
        }

        if (UsesPll3)
        {
            if ((Pll1Source == Pll1ClockSource.HseCrystal && HseCrystalHz == 0) ||
                Pll3M is < 1 or > 63 || Pll3N is < 4 or > 512 ||
                PllSourceHz % Pll3M != 0)
                throw new InvalidDataException("OSCFG_CLOCK: PLL3 requires valid shared PLL source and legal Pll3M (1..63), Pll3N (4..512) dividers");
            if (UsbSource == UsbClockSource.Pll3Q && Pll3Q is < 1 or > 128)
                throw new InvalidDataException("OSCFG_CLOCK: Pll3Q divider must be within 1..128 when UsbSource=Pll3Q");
            if (UsbSource != UsbClockSource.Pll3Q && Pll3Q != 0 && Pll3Q > 128)
                throw new InvalidDataException("OSCFG_CLOCK: Pll3Q divider must be within 1..128");
            if (UsbSource == UsbClockSource.Pll3Q && (Pll3P is < 2 or > 128 || Pll3R is < 2 or > 128))
                throw new InvalidDataException("OSCFG_CLOCK: PLL3P and PLL3R must be within 2..128 to prevent RCC PLL3DIVR underflow");
            if (UsesPll3R && Pll3R is < 2 or > 128)
                throw new InvalidDataException("OSCFG_CLOCK: PLL3R must be within 2..128 when I2C uses PLL3R");
            if (Pll3P != 0 && Pll3P is < 2 or > 128)
                throw new InvalidDataException("OSCFG_CLOCK: PLL3P must be within 2..128");
            uint pll3InHz = PllSourceHz / Pll3M;
            if (pll3InHz is < 1_000_000u or > 16_000_000u)
                throw new InvalidDataException("OSCFG_CLOCK: PLL3 input reference frequency must be within 1..16 MHz");
            bool validVco = pll3InHz < 2_000_000u
                ? Pll3VcoHz is >= 150_000_000UL and <= 420_000_000UL
                : Pll3VcoHz is >= 192_000_000UL and <= 836_000_000UL;
            if (!validVco)
                throw new InvalidDataException("OSCFG_CLOCK: PLL3 VCO frequency out of H723 range");
            if (UsbSource == UsbClockSource.Pll3Q)
            {
                if (UsbHostClockRequired && Pll1Source != Pll1ClockSource.HseCrystal)
                    throw new InvalidDataException("OSCFG_CLOCK: USB Host mode requires HSE crystal reference for PLL3Q (+/-500 ppm)");
                if (!IsUsbClockInRange(Pll3VcoHz, Pll3Q, UsbHostClockRequired))
                    throw new InvalidDataException(UsbHostClockRequired
                        ? $"OSCFG_CLOCK: PLL3Q ({Pll3QHz} Hz) must be 48 MHz +/- 500 ppm for USB Host mode"
                        : $"OSCFG_CLOCK: PLL3Q ({Pll3QHz} Hz) must be 48 MHz +/- 0.25% for USB");
            }
            if (UsesPll3R && ((Pll3VcoHz + Pll3R - 1UL) / Pll3R > 137_500_000UL || Pll3RHz == 0u))
                throw new InvalidDataException("OSCFG_CLOCK: PLL3R output exceeds 137.5 MHz I2C kernel clock ceiling");
            if (AdcSource == AdcClockSource.Pll3R && ((Pll3VcoHz + Pll3R - 1UL) / Pll3R > MaxAdcKernelHz || Pll3RHz == 0u))
                throw new InvalidDataException($"OSCFG_CLOCK: PLL3R ({Pll3RHz} Hz) exceeds 100 MHz ADC kernel clock ceiling (f_ADC <= 50 MHz after async /2)");
        }
        else if (Pll3M != 0 || Pll3N != 0 || Pll3P != 0 || Pll3Q != 0 || Pll3R != 0)
        {
            throw new InvalidDataException("OSCFG_CLOCK: Pll3M/Pll3N/Pll3P/Pll3Q/Pll3R must be 0 unless PLL3 is used (UsbSource=Pll3Q or I2C Pll3R)");
        }

        if (UsbSource != UsbClockSource.Pll3Q)
        {
            if (UsbSource == UsbClockSource.Pll1Q)
            {
                if (SystemSource != SystemClockSource.Pll1P)
                    throw new InvalidDataException("OSCFG_CLOCK: UsbSource=Pll1Q requires SystemSource=Pll1P");
                if (UsbHostClockRequired && Pll1Source != Pll1ClockSource.HseCrystal)
                    throw new InvalidDataException("OSCFG_CLOCK: USB Host mode requires HSE crystal reference for PLL1Q (+/-500 ppm)");
                if (!IsUsbClockInRange(VcoHz, EffectivePll1Q, UsbHostClockRequired))
                    throw new InvalidDataException(UsbHostClockRequired
                        ? $"OSCFG_CLOCK: PLL1Q ({Pll1QHz} Hz) must be 48 MHz +/- 500 ppm for USB Host mode"
                        : $"OSCFG_CLOCK: PLL1Q ({Pll1QHz} Hz) must be 48 MHz +/- 0.25% for USB");
            }
            else if (UsbSource == UsbClockSource.Hsi48)
            {
                if (UsbHostClockRequired && !HasLseCrystal)
                    throw new InvalidDataException("OSCFG_CLOCK: UsbSource=Hsi48 is rejected in USB Host mode without a 32.768 kHz LSE crystal");
            }
            else if (UsbHostClockRequired)
            {
                throw new InvalidDataException("OSCFG_CLOCK: USB Host mode requires an enabled 48 MHz USB clock source");
            }
        }
        if (!CoreDivider(CpuDivider) || !CoreDivider(AhbDivider) || SystemHz % CpuDivider != 0 ||
            CpuHz % AhbDivider != 0 || HclkHz > 275_000_000)
            throw new InvalidDataException("OSCFG_CLOCK: invalid H723 CPU or AHB frequency/divider");
        foreach (var divider in new[] { Apb1Divider, Apb2Divider, Apb3Divider, Apb4Divider })
            if (divider is not (1 or 2 or 4 or 8 or 16) || HclkHz % divider != 0 ||
                HclkHz / divider > 137_500_000)
                throw new InvalidDataException("OSCFG_CLOCK: invalid H723 APB frequency/divider");
        if (Usart16910Source is { } u16 && u16 is not (UartClockSource.Pclk2 or UartClockSource.Hsi))
            throw new InvalidDataException("OSCFG_CLOCK: Usart16910Source must be Pclk2 or Hsi");
        if (Usart234578Source is { } u23 && u23 is not (UartClockSource.Pclk1 or UartClockSource.Hsi))
            throw new InvalidDataException("OSCFG_CLOCK: Usart234578Source must be Pclk1 or Hsi");
        if (Lpuart1Source is { } lp && lp is not (UartClockSource.Pclk1 or UartClockSource.Hsi))
            throw new InvalidDataException("OSCFG_CLOCK: Lpuart1Source must be Pclk1 or Hsi");
    }

    public override IReadOnlyDictionary<string, string> HalFields(
        IEnumerable<(UartPeripheral Instance, UartClockSource Source)> selection)
    {
        static string N(uint value) => value.ToString(CultureInfo.InvariantCulture);
        var enabled = selection.ToArray();
        UartClockSource Group(bool apb2)
        {
            var sources = enabled.Where(u => OnApb2(u.Instance) == apb2).Select(u => u.Source).Distinct().ToArray();
            if (sources.Length > 1) throw new InvalidDataException("OSCFG_CLOCK: UARTs sharing an RCC mux must select the same source.");
            return sources.Length == 1 ? sources[0] : apb2 ? UartClockSource.Pclk2 : UartClockSource.Pclk1;
        }
        const string vosScale = "PWR_REGULATOR_VOLTAGE_SCALE0";
        (uint flashStepHz, uint maxHclkHz) = VosLimits(vosScale);
        return new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["VosScale"] = vosScale,
            ["FlashStepHz"] = N(flashStepHz),
            ["MaxHclkHz"] = N(maxHclkHz),
            ["PLLSource"] = Pll1Source == Pll1ClockSource.HseCrystal ? "RCC_PLLSOURCE_HSE" : "RCC_PLLSOURCE_HSI",
            ["PLLM"] = N(Pll1M), ["PLLN"] = N(Pll1N), ["PLLP"] = N(Pll1P),
            ["PLLRGE"] = "RCC_PLL1VCIRANGE_1",
            ["SYSCLKSource"] = SystemSource == SystemClockSource.Pll1P ? "RCC_SYSCLKSOURCE_PLLCLK" : "RCC_SYSCLKSOURCE_HSI",
            ["SYSCLKDivider"] = "RCC_SYSCLK_DIV" + N(CpuDivider),
            ["AHBCLKDivider"] = "RCC_HCLK_DIV" + N(AhbDivider),
            ["APB1CLKDivider"] = "RCC_APB1_DIV" + N(Apb1Divider),
            ["APB2CLKDivider"] = "RCC_APB2_DIV" + N(Apb2Divider),
            ["APB3CLKDivider"] = "RCC_APB3_DIV" + N(Apb3Divider),
            ["APB4CLKDivider"] = "RCC_APB4_DIV" + N(Apb4Divider),
            ["Usart16910ClockSelection"] = Group(true) == UartClockSource.Pclk2
                ? "RCC_USART16910CLKSOURCE_D2PCLK2" : "RCC_USART16910CLKSOURCE_HSI",
            ["Usart234578ClockSelection"] = Group(false) == UartClockSource.Pclk1
                ? "RCC_USART234578CLKSOURCE_PCLK1" : "RCC_USART234578CLKSOURCE_HSI",
            ["Usart16910KernelHz"] = N(Group(true) == UartClockSource.Hsi ? HsiHz : Pclk2Hz),
            ["Usart234578KernelHz"] = N(Group(false) == UartClockSource.Hsi ? HsiHz : HclkHz / Apb1Divider)
        };
    }

    private static (uint FlashStepHz, uint MaxHclkHz) VosLimits(string vosScale) => vosScale switch
    {
        "PWR_REGULATOR_VOLTAGE_SCALE0" => (70_000_000u, 275_000_000u),
        "PWR_REGULATOR_VOLTAGE_SCALE1" => (70_000_000u, 225_000_000u),
        "PWR_REGULATOR_VOLTAGE_SCALE2" => (55_000_000u, 165_000_000u),
        "PWR_REGULATOR_VOLTAGE_SCALE3" => (45_000_000u, 135_000_000u),
        _ => throw new InvalidDataException($"Unsupported STM32H723 VOS scale: {vosScale}.")
    };

    private static bool OnApb2(UartPeripheral instance) =>
        H723HalRoutes.Uarts.TryGetValue(instance.Name, out var uart) ? uart.Apb2 :
            throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 UART kernel clock for {instance.Name}");

    public override uint UartKernelHz(UartPeripheral instance, UartClockSource source) => source switch
    {
        UartClockSource.Pclk1 when !OnApb2(instance) => Pclk1Hz,
        UartClockSource.Pclk2 when OnApb2(instance) => Pclk2Hz,
        UartClockSource.Hsi => HsiHz,
        _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported {instance.Name} kernel source")
    };

    public override uint SpiKernelHz(SPIPeripheral instance)
    {
        ArgumentNullException.ThrowIfNull(instance);
        return instance.Name switch
        {
            "SPI1" or "SPI2" or "SPI3" => SystemSource == SystemClockSource.Pll1P ? Pll1QHz : HsiHz,
            "SPI4" or "SPI5" => Pclk2Hz <= 125_000_000u ? Pclk2Hz : HsiHz,
            "SPI6" => Pclk4Hz <= 125_000_000u ? Pclk4Hz : HsiHz,
            _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 SPI kernel clock for {instance.Name}")
        };
    }

    public override uint SdmmcKernelHz(SDMMCPeripheral instance)
    {
        ArgumentNullException.ThrowIfNull(instance);
        return instance.Name switch
        {
            "SDMMC1" or "SDMMC2" => SdmmcKerHz,
            _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 SDMMC kernel clock for {instance.Name}")
        };
    }

    public override uint UsbKernelHz(USBPeripheral instance)
    {
        ArgumentNullException.ThrowIfNull(instance);
        return instance.Name switch
        {
            "USB1_OTG_HS" => UsbKerHz,
            _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 USB kernel clock for {instance.Name}")
        };
    }

    public override uint FmcKernelHz(FMCPeripheral instance)
    {
        ArgumentNullException.ThrowIfNull(instance);
        return instance.Name switch
        {
            "FMC" => FmcKerHz,
            _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 FMC kernel clock for {instance.Name}")
        };
    }

    public override uint OspiKernelHz(OCTOSPIPeripheral instance)
    {
        ArgumentNullException.ThrowIfNull(instance);
        return instance.Name switch
        {
            "OCTOSPI1" or "OCTOSPI2" => OspiKerHz,
            _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 OCTOSPI kernel clock for {instance.Name}")
        };
    }

    public override uint I2cKernelHz(I2CPeripheral instance)
    {
        ArgumentNullException.ThrowIfNull(instance);
        return instance.Name switch
        {
            "I2C1" or "I2C2" or "I2C3" or "I2C5" => I2c1235KerHz,
            "I2C4" => I2c4KerHz,
            _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 I2C kernel clock for {instance.Name}")
        };
    }

    public override uint TimKernelHz(TIMPeripheral instance)
    {
        ArgumentNullException.ThrowIfNull(instance);
        return instance.ApbBus switch
        {
            1 => TimApb1KernelHz,
            2 => TimApb2KernelHz,
            _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 TIM kernel clock for {instance.Name}")
        };
    }

    public override uint AdcKernelHz(ADCPeripheral instance)
    {
        ArgumentNullException.ThrowIfNull(instance);
        return instance.Name switch
        {
            "ADC1" or "ADC2" or "ADC3" => AdcKerHz,
            _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 ADC kernel clock for {instance.Name}")
        };
    }

    public override uint FdcanKernelHz(FDCANPeripheral instance)
    {
        ArgumentNullException.ThrowIfNull(instance);
        return instance.Name switch
        {
            "FDCAN1" or "FDCAN2" or "FDCAN3" => FdcanKerHz,
            _ => throw new InvalidDataException($"OSCFG_CLOCK: unsupported H723 FDCAN kernel clock for {instance.Name}")
        };
    }
}
