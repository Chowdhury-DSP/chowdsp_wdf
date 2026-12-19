#include <catch2/catch2.hpp>

#include "BassmanToneStack.h"
#include "BassmanToneStackPoly.h"
#include "BaxandallEQ.h"
#include "BaxandallEQPoly.h"

constexpr double fs = 48000.0f;

void bassmanFreqTest (float lowPot, float highPot, float sineFreq, float expGainDB, float maxErr)
{
    Tonestack<double> tonestack;
    tonestack.prepare (fs);
    tonestack.setParams ((double) highPot, (double) lowPot, 1.0);

    double magnitude = 0.0;
    for (int n = 0; n < (int) fs; ++n)
    {
        const auto x = std::sin (2.0 * M_PI * (double) n * sineFreq / fs);
        const auto y = tonestack.processSample (x);

        if (n > 1000)
            magnitude = std::max (magnitude, std::abs (y));
    }

    auto actualGainDB = 20.0 * std::log10 (magnitude);
    REQUIRE (actualGainDB == Approx (expGainDB).margin (maxErr));
}

void bassmanPolyFreqTest (float lowPot, float highPot, float sineFreq, float expGainDB, float maxErr)
{
    TonestackPoly<double> tonestack;
    tonestack.prepare (fs);
    tonestack.setParams ((double) highPot, (double) lowPot, 1.0);

    double magnitude = 0.0;
    for (int n = 0; n < (int) fs; ++n)
    {
        const auto x = std::sin (2.0 * M_PI * (double) n * sineFreq / fs);
        const auto y = tonestack.processSample (x);

        if (n > 1000)
            magnitude = std::max (magnitude, std::abs (y));
    }

    auto actualGainDB = 20.0 * std::log10 (magnitude);
    REQUIRE (actualGainDB == Approx (expGainDB).margin (maxErr));
}

void baxandallFreqTest (float bassParam, float trebleParam, float sineFreq, float expGainDB, float maxErr)
{
    BaxandallWDF baxandall;
    baxandall.prepare (fs);
    baxandall.setParams (bassParam, trebleParam);

    float magnitude = 0.0f;
    for (int n = 0; n < (int) fs; ++n)
    {
        const auto x = std::sin (2.0f * (float) M_PI * (float) n * sineFreq / (float) fs);
        const auto y = baxandall.processSample (x);

        if (n > 1000)
            magnitude = std::max (magnitude, std::abs (y));
    }

    auto actualGainDB = 20.0f * std::log10 (magnitude);
    REQUIRE (actualGainDB == Approx (expGainDB).margin (maxErr));
}

void baxandallPolyFreqTest (float bassParam, float trebleParam, float sineFreq, float expGainDB, float maxErr)
{
    BaxandallWDFPoly baxandall;
    baxandall.prepare (fs);
    baxandall.setParams (bassParam, trebleParam);

    float magnitude = 0.0f;
    for (int n = 0; n < (int) fs; ++n)
    {
        const auto x = std::sin (2.0f * (float) M_PI * (float) n * sineFreq / (float) fs);
        const auto y = baxandall.processSample (x);

        if (n > 1000)
            magnitude = std::max (magnitude, std::abs (y));
    }

    auto actualGainDB = 20.0f * std::log10 (magnitude);
    REQUIRE (actualGainDB == Approx (expGainDB).margin (maxErr));
}

/** Scattering matrix of a two-port parallel junction (resistive source, capacitor). */
struct ParallelImpedanceCalc
{
    template <typename RType>
    static void calcImpedance (RType& R)
    {
        const auto impedances = R.getPortImpedances();
        const auto Gs = 1.0 / impedances[0];
        const auto Gc = 1.0 / impedances[1];
        const auto Gt = Gs + Gc;
        const double S[2][2] = { { 2.0 * Gs / Gt - 1.0, 2.0 * Gc / Gt },
                                 { 2.0 * Gs / Gt, 2.0 * Gc / Gt - 1.0 } };
        R.setSMatrixData (S);
    }
};

/**
 * RC low-pass (resistive voltage source in parallel with a capacitor) built on a
 * root R-type adaptor, compared sample by sample with the bilinear transform of
 * H(s) = 1 / (1 + sRC), which is what the WDF should compute exactly.
 */
template <typename RootType, typename SourceType, typename OutputFunc>
void rootRtypeRCTest (RootType& root, SourceType& vs, OutputFunc&& capVoltage, double R, double C)
{
    const auto k = 2.0 * fs * R * C;
    const auto b0 = 1.0 / (1.0 + k);
    const auto a1 = (1.0 - k) / (1.0 + k);

    double x1 = 0.0, y1 = 0.0, maxError = 0.0;
    for (int n = 0; n < 2000; ++n)
    {
        const auto x = n == 0 ? 1.0 : 0.0;
        const auto yExp = b0 * (x + x1) - a1 * y1;
        x1 = x;
        y1 = yExp;

        vs.setVoltage (x);
        root.compute();
        maxError = std::max (maxError, std::abs (capVoltage() - yExp));
    }

    REQUIRE (maxError < 1.0e-12);
}

TEST_CASE ("RType Test")
{
    SECTION ("Bassman Bass Test")
    {
        bassmanFreqTest (0.5f, 0.001f, 60.0f, -1.6f, 0.5f);
    }

    SECTION ("Bassman Treble Test")
    {
        bassmanFreqTest (0.999f, 0.999f, 15000.0f, -0.1f, 0.5f);
    }

    SECTION ("Bassman Poly Bass Test")
    {
        bassmanPolyFreqTest (0.5f, 0.001f, 60.0f, -1.6f, 0.5f);
    }

    SECTION ("Bassman Poly Treble Test")
    {
        bassmanPolyFreqTest (0.999f, 0.999f, 15000.0f, -0.1f, 0.5f);
    }

    SECTION ("Baxandall Bass Test")
    {
        baxandallFreqTest (0.0001f, 0.1f, 20.0f, -3.0f, 0.5f);
    }

    SECTION ("Baxandall Treble Test")
    {
        baxandallFreqTest (0.1f, 0.015f, 20000.0f, -8.0f, 0.5f);
    }

    SECTION ("Baxandall Poly Bass Test")
    {
        baxandallPolyFreqTest (0.0001f, 0.1f, 20.0f, -3.0f, 0.5f);
    }

    SECTION ("Baxandall Poly Treble Test")
    {
        baxandallPolyFreqTest (0.1f, 0.015f, 20000.0f, -8.0f, 0.5f);
    }

    SECTION ("Root RType RC Test")
    {
        constexpr double R = 1.0e3, C = 1.0e-6;
        wdft::ResistiveVoltageSourceT<double> vs { R };
        wdft::CapacitorT<double> c { C, fs };
        wdft::RootRtypeAdaptor<double, ParallelImpedanceCalc, decltype (vs), decltype (c)> root { vs, c };
        root.calcImpedance();

        rootRtypeRCTest (
            root, vs, [&c]
            { return wdft::voltage<double> (c); },
            R,
            C);
    }

    SECTION ("Root RType Poly RC Test")
    {
        constexpr double R = 1.0e3, C = 1.0e-6;
        wdf::ResistiveVoltageSource<double> vs { R };
        wdf::Capacitor<double> c { C, fs };
        wdf::RootRtypeAdaptor<double> root { { &vs, &c } };
        root.impedanceCalculator = [] (wdf::RootRtypeAdaptor<double>& R)
        {
            const auto Gs = 1.0 / R.getPortImpedance (0);
            const auto Gc = 1.0 / R.getPortImpedance (1);
            const auto Gt = Gs + Gc;
            const double S[2][2] = { { 2.0 * Gs / Gt - 1.0, 2.0 * Gc / Gt },
                                     { 2.0 * Gs / Gt, 2.0 * Gc / Gt - 1.0 } };
            R.setSMatrixData (S);
        };
        root.calcImpedance();

        rootRtypeRCTest (
            root, vs, [&c]
            { return c.voltage(); },
            R,
            C);
    }
}
