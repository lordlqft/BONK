# BONK! — The Ultimate Punch Machine (v0.1 scaffold)

Transient shaper + saturation + clipper VST3 (JUCE 8, C++20, CMake).

## Build (Windows x64, Visual Studio 2022)
Requirements: Visual Studio 2022 (Desktop C++ workload), CMake >= 3.22, Git.

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
JUCE 8.0.6 is downloaded automatically (first configure needs internet).

Output:
- `build\BONK_artefacts\Release\VST3\BONK.vst3`
- `build\BONK_artefacts\Release\Standalone\BONK.exe` (quick test without a DAW)

## Install
Admin PowerShell in the project root:
```
powershell -ExecutionPolicy Bypass -File Scripts\install.ps1
```
Or copy `BONK.vst3` manually to `C:\Program Files\Common Files\VST3\`.
In FL Studio: Options > Manage plugins > Find installed plugins (verify scan).

## Signal chain
Input gain -> Transient shaper (PUNCH) -> 2x oversampled [Crunch -> Tone -> Clip] -> Dry/Wet (latency-compensated) -> Output gain.
The plugin reports its oversampling latency to the host.

## Controls
- PUNCH: Attack, Sustain (-100..+100%, up to +/-12 dB), Punch intensity, Detect speed (ms).
- CRUNCH: Drive, Crunch amount (blend), Tone (low-pass 800 Hz..20 kHz), Soft/Hard type.
- CLIP: Clip intensity (pushes up to +18 dB into the clipper), Ceiling, Soft/Hard type.
- MIX: Input, Output, Dry/Wet, Overload threshold. RANDOM! button randomises PUNCH/CRUNCH/CLIP.
