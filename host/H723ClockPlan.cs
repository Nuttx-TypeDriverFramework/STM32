namespace ST.STM32.STM32H7.STM32H723;

public enum Pll1ClockSource { HseCrystal, Hsi }
public enum SystemClockSource { Pll1P, Hsi }
public enum Usart1ClockSource { Pclk2, Hsi }

public sealed class H723ClockPlan
{
    public const uint HsiHz = 64_000_000;
    public required uint HseCrystalHz { get; init; }
    public required Pll1ClockSource Pll1Source { get; init; }
    public required uint Pll1M { get; init; }
    public required uint Pll1N { get; init; }
    public required uint Pll1P { get; init; }
    public required SystemClockSource SystemSource { get; init; }
    public required uint CpuDivider { get; init; }
    public required uint AhbDivider { get; init; }
    public required uint Apb1Divider { get; init; }
    public required uint Apb2Divider { get; init; }
    public required uint Apb3Divider { get; init; }
    public required uint Apb4Divider { get; init; }

    public uint CpuHz => SystemHz / CpuDivider;
    public uint HclkHz => CpuHz / AhbDivider;
    public uint Pclk2Hz => HclkHz / Apb2Divider;
    private uint PllSourceHz => Pll1Source == Pll1ClockSource.HseCrystal ? HseCrystalHz : HsiHz;
    private ulong VcoHz => (ulong)(PllSourceHz / Pll1M) * Pll1N;
    private uint SystemHz => SystemSource == SystemClockSource.Hsi ? HsiHz : (uint)(VcoHz / Pll1P);

    public void Validate()
    {
        static bool CoreDivider(uint divider) => divider is 1 or 2 or 4 or 8 or 16 or 64 or 128 or 256 or 512;
        if (!Enum.IsDefined(Pll1Source) || !Enum.IsDefined(SystemSource) ||
            HseCrystalHz == 0 || Pll1M is < 1 or > 63 || Pll1N is < 4 or > 512 ||
            Pll1P is < 1 or > 128 || (Pll1P != 1 && Pll1P % 2 != 0) ||
            PllSourceHz % Pll1M != 0 || PllSourceHz / Pll1M is < 2_000_000 or >= 4_000_000 ||
            VcoHz is < 192_000_000 or > 836_000_000 || VcoHz % Pll1P != 0 ||
            VcoHz / Pll1P > 550_000_000)
            throw new InvalidDataException("OSCFG_CLOCK: PLL1 requires a 2 to <4 MHz input, wide VCO, and legal H723 PLL1P output");
        if (!CoreDivider(CpuDivider) || !CoreDivider(AhbDivider) || SystemHz % CpuDivider != 0 ||
            CpuHz % AhbDivider != 0 || HclkHz > 275_000_000)
            throw new InvalidDataException("OSCFG_CLOCK: invalid H723 CPU or AHB frequency/divider");
        foreach (var divider in new[] { Apb1Divider, Apb2Divider, Apb3Divider, Apb4Divider })
            if (divider is not (1 or 2 or 4 or 8 or 16) || HclkHz % divider != 0 ||
                HclkHz / divider > 137_500_000)
                throw new InvalidDataException("OSCFG_CLOCK: invalid H723 APB frequency/divider");
    }

    public uint UartKernelHz(Usart1ClockSource source) => source switch
    {
        Usart1ClockSource.Pclk2 => Pclk2Hz,
        Usart1ClockSource.Hsi => HsiHz,
        _ => throw new InvalidDataException("OSCFG_CLOCK: unsupported USART1 kernel source")
    };
}
