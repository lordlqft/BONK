# DEVELOPMENT_STATUS

Status: Phase 1-2 source complete. NOT yet compiled to a binary by the author
(only syntax-checked against JUCE 8.0.6 headers on Linux). First real build must be done on Windows.

## Done (in source)
- CMake + JUCE FetchContent, VST3 + Standalone targets
- 14 automatable parameters (APVTS), state save/load
- DSP: transient shaper, soft/hard saturation, tone, soft/hard clipper with ceiling, dry/wet, in/out gain
- 2x oversampling with latency reporting and dry-path compensation; no allocation in processBlock
- GUI: custom cartoon knobs, resizable, output meter, OVERLOAD lamp, RANDOM! button

## Not done
- Phase 3: cartoon character, sprite animation, COMBO, MAXIMUM BONK, character reacting to audio/params
- Phase 4: preset browser + factory presets, final polish, CPU profiling, stability tests in FL Studio
- Custom typography/hand-drawn assets

## Next steps
1. Build on Windows (README.md). Fix any compile errors first.
2. Test in FL Studio: pass-through at Crunch 0%, automation, project save/reload, latency.
3. Then Phase 3 (character).
