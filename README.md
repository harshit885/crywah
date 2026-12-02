# Cry Wah

A Cry Baby (GCB-95 style) wah plugin: VST3 (Windows/macOS/Linux), AU (macOS) and a standalone app.
The sound comes from a circuit-style model (resonant state-variable band-pass, exponential sweep
from about 450 Hz heel to about 1.8 kHz toe), not from a trained network. It is original code
and not a copy of any commercial product.

## Controls
| Control | What it does |
|---|---|
| Mode | Manual (pedal), Auto-Wah (follows your picking), LFO (sweeps on its own) |
| Pedal | Sweep position, heel to toe. Automate it, or drive it with a MIDI pedal |
| Resonance (Q) | How vocal/sharp the peak is. About 5 is close to a real Cry Baby |
| Heel / Toe Freq | Change the sweep range |
| Auto Sensitivity / Decay | Auto-wah response |
| LFO Rate | Speed in LFO mode |
| Level, Mix | Makeup gain; dry/wet (100% wet = real pedal behaviour) |

MIDI CC 4 (Foot Controller, what most expression pedals send) moves the Pedal control.

## Build
Needs CMake 3.22+ and a C++17 compiler. JUCE is downloaded automatically.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

Output is in `build/CryWah_artefacts/`. Or push this folder to GitHub: the included workflow builds
all three platforms and uploads the plugins as downloadable artifacts.

Quick DSP check without JUCE:

    g++ -std=c++17 -O2 -o wah_test tests/wah_test.cpp && ./wah_test demo.wav

## Using it with a Blackstar ID:Core V4
The amp can't host third-party plugins itself. It works as the USB audio interface:

1. Install Blackstar's USB audio driver (Windows needs it for low latency/ASIO) and pick the
   ID:Core as the audio device in your DAW or in Cry Wah Standalone.
2. Put Cry Wah first on the guitar track, before any amp-sim or cab plugin. A wah always goes
   before the amp.
3. Keep latency low (64-128 sample buffer), and turn off double monitoring if you hear doubling.
4. Important: check which signal the amp sends over USB. If it is the amp's own post-amp sound,
   the wah will end up after the amp model, which sounds wrong. For a true pre-amp wah, use the
   amp's clean/DI-style USB output or a setup where the dry guitar reaches the computer.
