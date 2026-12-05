using System.Globalization;

namespace ST.STM32.STM32H7.Host;

public readonly record struct Stm32H7I2cTimingSolution(
    uint TimingR,
    byte Presc,
    byte SclDel,
    byte SdaDel,
    byte SclH,
    byte SclL,
    uint ActualSpeedHz,
    double ErrorPercent);

/// <summary>
/// RM0468 §51.4.10 / AN4235 I2C_TIMINGR solver.
/// Enumerates PRESC = 0..15 to produce a deterministic, spec-compliant TIMINGR
/// register value for Standard Mode (<= 100 kHz), Fast Mode (<= 400 kHz), and
/// Fast-mode Plus (<= 1 MHz) without magic numbers.
/// </summary>
public static class Stm32H7I2cTimingSolver
{
    public const uint MaxSpeedHz = 1_000_000u;
    public const byte MaxDnf = 15;

    private readonly record struct I2cModeSpec(
        string Name,
        double TLowMinNs,
        double THighMinNs,
        double TSuDatMinNs,
        double THdDatMinNs,
        double TVdDatMaxNs,
        uint MaxRiseNs,
        uint MaxFallNs);

    private static readonly I2cModeSpec StandardMode = new(
        "Standard Mode (<=100 kHz)",
        TLowMinNs: 4700.0,
        THighMinNs: 4000.0,
        TSuDatMinNs: 250.0,
        THdDatMinNs: 0.0,
        TVdDatMaxNs: 3450.0,
        MaxRiseNs: 1000u,
        MaxFallNs: 300u);

    private static readonly I2cModeSpec FastMode = new(
        "Fast Mode (<=400 kHz)",
        TLowMinNs: 1300.0,
        THighMinNs: 600.0,
        TSuDatMinNs: 100.0,
        THdDatMinNs: 0.0,
        TVdDatMaxNs: 900.0,
        MaxRiseNs: 300u,
        MaxFallNs: 300u);

    private static readonly I2cModeSpec FastModePlus = new(
        "Fast-mode Plus (<=1 MHz)",
        TLowMinNs: 500.0,
        THighMinNs: 260.0,
        TSuDatMinNs: 50.0,
        THdDatMinNs: 0.0,
        TVdDatMaxNs: 450.0,
        MaxRiseNs: 120u,
        MaxFallNs: 120u);

    public static bool TrySolve(
        uint kernelHz,
        uint speedHz,
        uint riseTimeNs,
        uint fallTimeNs,
        bool analogFilter,
        byte dnf,
        out Stm32H7I2cTimingSolution solution,
        out string error)
    {
        solution = default;
        error = string.Empty;

        if (kernelHz == 0u)
        {
            error = "I2C kernel clock is 0 Hz.";
            return false;
        }

        if (speedHz == 0u || speedHz > MaxSpeedHz)
        {
            error = string.Create(CultureInfo.InvariantCulture,
                $"I2C target speed {speedHz} Hz must be within 1..{MaxSpeedHz} Hz.");
            return false;
        }

        if (dnf > MaxDnf)
        {
            error = string.Create(CultureInfo.InvariantCulture,
                $"I2C digital noise filter DNF ({dnf}) must be within 0..{MaxDnf}.");
            return false;
        }

        I2cModeSpec spec = speedHz <= 100_000u
            ? StandardMode
            : speedHz <= 400_000u
                ? FastMode
                : FastModePlus;

        if (riseTimeNs > spec.MaxRiseNs)
        {
            error = string.Create(CultureInfo.InvariantCulture,
                $"I2C riseTimeNs ({riseTimeNs} ns) exceeds {spec.Name} specification limit ({spec.MaxRiseNs} ns).");
            return false;
        }

        if (fallTimeNs > spec.MaxFallNs)
        {
            error = string.Create(CultureInfo.InvariantCulture,
                $"I2C fallTimeNs ({fallTimeNs} ns) exceeds {spec.Name} specification limit ({spec.MaxFallNs} ns).");
            return false;
        }

        double tI2cClk = 1_000_000_000.0 / kernelHz;
        double tAfMin = analogFilter ? 50.0 : 0.0;
        double tAfMax = analogFilter ? 260.0 : 0.0;
        double tDnf = dnf * tI2cClk;

        // RM0468 §51.4.10 synchronization delays
        double tSyncMin = tAfMin + tDnf + 2.0 * tI2cClk;
        double tSyncMax = tAfMax + tDnf + 3.0 * tI2cClk;
        double tSync1 = fallTimeNs + tSyncMin;
        double tSync2 = riseTimeNs + tSyncMin;
        double tTarget = 1_000_000_000.0 / speedHz;

        // RM0468 §51.4.10 data hold & setup bounds
        double tSdaDelMin = Math.Max(0.0, fallTimeNs + spec.THdDatMinNs - tAfMin - (dnf + 3) * tI2cClk);
        double tSdaDelMax = spec.TVdDatMaxNs - riseTimeNs - tAfMax - (dnf + 4) * tI2cClk;
        double tSclDelMin = riseTimeNs + spec.TSuDatMinNs;

        if (tSdaDelMax < 0.0 || tSdaDelMin > tSdaDelMax)
        {
            error = string.Create(CultureInfo.InvariantCulture,
                $"I2C kernel clock {kernelHz} Hz cannot satisfy SDADEL timing bounds for {speedHz} Hz (rise={riseTimeNs} ns, fall={fallTimeNs} ns, AF={analogFilter}, DNF={dnf}).");
            return false;
        }

        double tRemaining = tTarget - tSync1 - tSync2;
        if (tRemaining <= 0.0)
        {
            error = string.Create(CultureInfo.InvariantCulture,
                $"I2C kernel clock {kernelHz} Hz is too slow for {speedHz} Hz after sync/filter delays ({tSync1 + tSync2:0.#} ns >= period {tTarget:0.#} ns).");
            return false;
        }

        // Minimum SCL low/high durations per I2C spec + RM0468 internal filter constraint
        double reqLowNs = Math.Max(spec.TLowMinNs, tSyncMax + 1e-6);
        double reqHighNs = Math.Max(spec.THighMinNs, tI2cClk);
        double lowRatio = spec.TLowMinNs / (spec.TLowMinNs + spec.THighMinNs);

        bool found = false;
        Stm32H7I2cTimingSolution best = default;
        bool bestNotOverclocked = false;
        double bestAbsErr = double.PositiveInfinity;

        for (int presc = 0; presc <= 15; presc++)
        {
            double tPresc = (presc + 1) * tI2cClk;

            int sdaMin = (int)Math.Ceiling(tSdaDelMin / tPresc - 1e-9);
            int sdaMax = (int)Math.Floor(tSdaDelMax / tPresc + 1e-9);
            if (sdaMin < 0) sdaMin = 0;
            if (sdaMax > 15) sdaMax = 15;
            if (sdaMin > 15 || sdaMax < 0 || sdaMin > sdaMax)
                continue;

            int sclDel = (int)Math.Ceiling(tSclDelMin / tPresc - 1e-9) - 1;
            if (sclDel < 0) sclDel = 0;
            if (sclDel > 15)
                continue;

            int minLowFromDelays = sdaMin + sclDel + 1;
            int minLowTicks = Math.Max(minLowFromDelays, Math.Max(1, (int)Math.Ceiling(reqLowNs / tPresc - 1e-9)));
            int minHighTicks = Math.Max(1, (int)Math.Ceiling(reqHighNs / tPresc - 1e-9));
            if (minLowTicks > 256 || minHighTicks > 256)
                continue;

            int minTotalTicks = minLowTicks + minHighTicks;
            double idealTotal = tRemaining / tPresc;
            int candLo = Math.Max(minTotalTicks, (int)Math.Floor(idealTotal));
            int candHi = Math.Max(minTotalTicks, (int)Math.Ceiling(idealTotal) + 1);

            for (int totalTicks = candLo; totalTicks <= candHi; totalTicks++)
            {
                if (totalTicks > 512)
                    break;

                int extra = totalTicks - minTotalTicks;
                int lowTicks = minLowTicks + (int)Math.Round(extra * lowRatio);
                lowTicks = Math.Clamp(lowTicks, minLowTicks, 256);
                int highTicks = totalTicks - lowTicks;

                if (highTicks > 256)
                {
                    int shift = highTicks - 256;
                    lowTicks += shift;
                    highTicks = 256;
                }
                else if (highTicks < minHighTicks)
                {
                    int shift = minHighTicks - highTicks;
                    lowTicks -= shift;
                    highTicks = minHighTicks;
                }

                if (lowTicks < minLowTicks || lowTicks > 256 ||
                    highTicks < minHighTicks || highTicks > 256)
                {
                    continue;
                }

                double tActual = totalTicks * tPresc + tSync1 + tSync2;
                double actualHzD = 1_000_000_000.0 / tActual;

                // Never overclock beyond 0.5% above nominal speed, and reject solutions >15% slower.
                if (actualHzD > speedHz * 1.005 || actualHzD < speedHz * 0.85)
                    continue;

                bool notOverclocked = actualHzD <= speedHz + 1e-6;
                double absErr = Math.Abs(actualHzD - speedHz) / speedHz;

                bool isBetter = !found ||
                    (notOverclocked && !bestNotOverclocked) ||
                    (notOverclocked == bestNotOverclocked && absErr + 1e-9 < bestAbsErr) ||
                    (notOverclocked == bestNotOverclocked && Math.Abs(absErr - bestAbsErr) <= 1e-9 && presc < best.Presc);

                if (isBetter)
                {
                    byte bPresc = (byte)presc;
                    byte bSclDel = (byte)sclDel;
                    byte bSdaDel = (byte)sdaMin;
                    byte bSclH = (byte)(highTicks - 1);
                    byte bSclL = (byte)(lowTicks - 1);
                    uint timingr = ((uint)bPresc << 28) |
                                   ((uint)bSclDel << 20) |
                                   ((uint)bSdaDel << 16) |
                                   ((uint)bSclH << 8) |
                                   bSclL;
                    uint actualHz = (uint)Math.Round(actualHzD);
                    double errPct = (actualHzD - speedHz) * 100.0 / speedHz;

                    best = new Stm32H7I2cTimingSolution(
                        timingr, bPresc, bSclDel, bSdaDel, bSclH, bSclL, actualHz, errPct);
                    bestNotOverclocked = notOverclocked;
                    bestAbsErr = absErr;
                    found = true;
                }
            }
        }

        if (!found)
        {
            error = string.Create(CultureInfo.InvariantCulture,
                $"No valid RM0468 TIMINGR solution found for kernelHz={kernelHz} Hz, speedHz={speedHz} Hz (rise={riseTimeNs} ns, fall={fallTimeNs} ns, AF={analogFilter}, DNF={dnf}).");
            return false;
        }

        solution = best;
        return true;
    }

    public static Stm32H7I2cTimingSolution Solve(
        uint kernelHz,
        uint speedHz,
        uint riseTimeNs = 100,
        uint fallTimeNs = 20,
        bool analogFilter = true,
        byte dnf = 0)
    {
        if (!TrySolve(kernelHz, speedHz, riseTimeNs, fallTimeNs, analogFilter, dnf, out var sol, out var err))
        {
            throw new InvalidDataException($"OSCFG_CLOCK_CONFLICT: {err}");
        }
        return sol;
    }
}
