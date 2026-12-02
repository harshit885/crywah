// WahDsp.h - Cry Baby style wah core. Header-only, no JUCE dependency.
//
// Model: the GCB-95 wah is a resonant band-pass formed by an inductor and
// capacitor, swept by a pot. We model it as a trapezoidal (TPT) state-variable
// filter, which stays stable while the cutoff is modulated every sample.
//
// Sweep law: centre frequency moves exponentially between heel and toe, which
// matches how the pedal feels (equal pedal travel ~ equal musical interval).
#pragma once
#include <algorithm>
#include <cmath>

namespace wah
{
constexpr double kPi = 3.14159265358979323846;

enum class Mode { Manual = 0, Auto = 1, Lfo = 2 };

class Svf
{
public:
    void reset() { s1 = s2 = 0.0; }

    // Returns band-pass output. g = tan(pi*fc/fs), k = 1/Q (damping).
    inline double bandpass(double x, double g, double k)
    {
        const double a1 = 1.0 / (1.0 + g * (g + k));
        const double a2 = g * a1;
        const double a3 = g * a2;
        const double v3 = x - s2;
        const double v1 = a1 * s1 + a2 * v3;
        const double v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0 * v1 - s1;
        s2 = 2.0 * v2 - s2;
        return v1 * k; // peak gain normalised to ~unity at resonance
    }

private:
    double s1 = 0.0, s2 = 0.0;
};

struct Params
{
    Mode   mode       = Mode::Manual;
    double position   = 0.5;     // 0 = heel (back), 1 = toe (forward). Manual mode.
    double minHz      = 450.0;   // heel frequency (GCB-95 is roughly 400-500 Hz)
    double maxHz      = 1800.0;  // toe frequency (roughly 1.6-2.2 kHz)
    double q          = 5.0;     // resonance
    double autoSens   = 0.5;     // 0..1 envelope sensitivity (Auto)
    double autoDecayMs = 120.0;  // envelope release (Auto)
    double lfoRateHz  = 1.5;     // LFO speed (Lfo)
    double outputGain = 1.0;     // linear makeup gain
    double mix        = 1.0;     // 0 = dry, 1 = wet
};

class Wah
{
public:
    void prepare(double sampleRate)
    {
        fs = sampleRate;
        svf.reset();
        env = 0.0;
        lfoPhase = 0.0;
        posSmooth = 0.5;
        // ~5 ms smoothing stops zipper noise when the pedal position jumps
        posCoeff = 1.0 - std::exp(-1.0 / (0.005 * fs));
        hpState = 0.0;
        // gentle high-pass in front, like the pedal's input network (~40 Hz)
        hpCoeff = std::exp(-2.0 * kPi * 40.0 / fs);
    }

    void setParams(const Params& p) { prm = p; }

    // Current sweep position 0..1 (useful for the UI).
    double currentPosition() const { return posSmooth; }

    inline float processSample(float in)
    {
        double x = static_cast<double>(in);

        // input high-pass (one pole)
        const double hp = x - hpState;
        hpState = (1.0 - hpCoeff) * x + hpCoeff * hpState;
        x = hp;

        double target = prm.position;

        if (prm.mode == Mode::Auto)
        {
            const double a = std::abs(x);
            const double rel = std::exp(-1.0 / (std::max(1.0, prm.autoDecayMs) * 0.001 * fs));
            const double atk = std::exp(-1.0 / (0.002 * fs));
            env = (a > env) ? atk * env + (1.0 - atk) * a : rel * env + (1.0 - rel) * a;
            // sensitivity maps envelope to 0..1; soft-saturate so loud notes don't pin it
            const double drive = 2.0 + 28.0 * prm.autoSens;
            target = std::tanh(env * drive);
        }
        else if (prm.mode == Mode::Lfo)
        {
            lfoPhase += prm.lfoRateHz / fs;
            if (lfoPhase >= 1.0) lfoPhase -= 1.0;
            target = 0.5 - 0.5 * std::cos(2.0 * kPi * lfoPhase);
        }

        posSmooth += posCoeff * (target - posSmooth);

        const double pos = std::clamp(posSmooth, 0.0, 1.0);
        const double fc = prm.minHz * std::pow(prm.maxHz / prm.minHz, pos);
        const double g = std::tan(kPi * std::min(fc, 0.45 * fs) / fs);
        const double k = 1.0 / std::max(0.3, prm.q);

        double wet = svf.bandpass(x, g, k);

        // The real pedal gets slightly louder toward the toe; a mild tilt keeps
        // the level feeling similar to the hardware.
        wet *= (0.9 + 0.3 * pos);
        wet *= prm.outputGain;

        const double y = (1.0 - prm.mix) * static_cast<double>(in) + prm.mix * wet;
        return static_cast<float>(y);
    }

    void reset()
    {
        svf.reset();
        env = 0.0;
        hpState = 0.0;
    }

private:
    Params prm;
    Svf svf;
    double fs = 44100.0;
    double env = 0.0;
    double lfoPhase = 0.0;
    double posSmooth = 0.5, posCoeff = 0.01;
    double hpState = 0.0, hpCoeff = 0.995;
};
} // namespace wah
