// Standalone checks for the wah core: peak frequency tracks the sweep,
// output stays finite/stable under fast modulation, and a demo WAV is rendered.
#include "../src/WahDsp.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

static double peakHz(double pos, double fs)
{
    wah::Wah w;
    w.prepare(fs);
    wah::Params p;
    p.position = pos;
    w.setParams(p);

    // Measure gain at a grid of frequencies using sine bursts.
    double bestHz = 0, bestG = 0;
    for (double f = 200; f <= 3500; f *= 1.02)
    {
        w.reset();
        // let position smoothing settle
        for (int i = 0; i < 4000; ++i) w.processSample(0.f);
        double acc = 0; int n = 0;
        const int total = static_cast<int>(fs * 0.25);
        for (int i = 0; i < total; ++i)
        {
            float x = static_cast<float>(0.5 * std::sin(2 * wah::kPi * f * i / fs));
            float y = w.processSample(x);
            if (i > total / 2) { acc += double(y) * y; ++n; }
        }
        double g = std::sqrt(acc / n) / (0.5 / std::sqrt(2.0));
        if (g > bestG) { bestG = g; bestHz = f; }
    }
    return bestHz;
}

static void writeWav(const char* path, const std::vector<float>& d, int fs)
{
    FILE* f = std::fopen(path, "wb");
    if (!f) return;
    uint32_t dataBytes = uint32_t(d.size() * 2), riff = 36 + dataBytes, fmt = 16, sr = fs, br = fs * 2;
    uint16_t pcm = 1, ch = 1, ba = 2, bits = 16;
    std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f);
    std::fwrite(&fmt, 4, 1, f); std::fwrite(&pcm, 2, 1, f); std::fwrite(&ch, 2, 1, f);
    std::fwrite(&sr, 4, 1, f); std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bits, 2, 1, f);
    std::fwrite("data", 1, 4, f); std::fwrite(&dataBytes, 4, 1, f);
    for (float s : d) { int16_t v = int16_t(std::clamp(s, -1.f, 1.f) * 32767); std::fwrite(&v, 2, 1, f); }
    std::fclose(f);
}

int main(int argc, char** argv)
{
    const double fs = 48000.0;
    int fails = 0;

    const double heel = peakHz(0.0, fs), mid = peakHz(0.5, fs), toe = peakHz(1.0, fs);
    std::printf("peak frequency  heel=%.0f Hz  mid=%.0f Hz  toe=%.0f Hz\n", heel, mid, toe);
    if (std::abs(heel - 450) > 60)  { std::puts("FAIL heel"); ++fails; }
    if (std::abs(toe - 1800) > 200) { std::puts("FAIL toe");  ++fails; }
    if (!(heel < mid && mid < toe)) { std::puts("FAIL monotonic"); ++fails; }

    // Stability: white noise, hard modes, extreme settings.
    std::mt19937 rng(1);
    std::uniform_real_distribution<float> nd(-1.f, 1.f);
    for (int mode = 0; mode < 3; ++mode)
    {
        wah::Wah w; w.prepare(fs);
        wah::Params p; p.mode = static_cast<wah::Mode>(mode); p.q = 12; p.lfoRateHz = 20; p.autoSens = 1;
        w.setParams(p);
        float peak = 0;
        for (int i = 0; i < int(fs * 5); ++i)
        {
            float y = w.processSample(nd(rng));
            if (!std::isfinite(y)) { std::printf("FAIL non-finite mode %d\n", mode); ++fails; break; }
            peak = std::max(peak, std::abs(y));
        }
        std::printf("mode %d: max |y| = %.2f\n", mode, peak);
        if (peak > 20.f) { std::puts("FAIL level blow-up"); ++fails; }
    }

    // Demo: a plucked-ish E minor riff, heel->toe->heel sweep.
    if (argc > 1)
    {
        wah::Wah w; w.prepare(fs);
        std::vector<float> out;
        const double notes[] = {82.41, 123.47, 164.81, 196.0, 246.94, 329.63};
        const int noteLen = int(fs * 0.5);
        for (int n = 0; n < 12; ++n)
        {
            double f0 = notes[n % 6];
            for (int i = 0; i < noteLen; ++i)
            {
                double t = double(out.size()) / fs;
                wah::Params p; p.position = 0.5 - 0.5 * std::cos(2 * wah::kPi * 0.5 * t);
                w.setParams(p);
                double env = std::exp(-3.0 * i / fs);
                double s = 0;
                for (int h = 1; h <= 8; ++h) s += std::sin(2 * wah::kPi * f0 * h * i / fs) / h; // saw-ish
                out.push_back(w.processSample(float(0.3 * env * s)));
            }
        }
        writeWav(argv[1], out, int(fs));
        std::printf("wrote %s\n", argv[1]);
    }

    std::puts(fails ? "RESULT: FAILED" : "RESULT: ALL PASSED");
    return fails ? 1 : 0;
}
