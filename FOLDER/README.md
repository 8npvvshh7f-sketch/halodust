# Halodust

Granular glitch and texture processor (VST3; AU and Standalone targets are set up for macOS and Windows builds).

## Build
Needs CMake 3.22+ and a C++17 compiler. JUCE is downloaded automatically.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target Halodust_VST3 -j

Or pass `-DJUCE_DIR=/path/to/JUCE`. Linux needs the usual JUCE dev packages (ALSA, freetype, X11, fontconfig).
The built plugin is under `build/Halodust_artefacts/Release/VST3/` (copy it to your VST3 folder).
On macOS/Windows the same command also builds AU (macOS) and Standalone.

## Tests (no audio hardware needed)
    cmake -S . -B build -DHALODUST_TESTS=ON && cmake --build build --target dsp_test host_test -j
    build/dsp_test            # engine: dry path, presets, extremes, allocations, sample rates
    build/host_test_artefacts/Release/host_test path/to/Halodust.vst3

The engine (`core/`) has no JUCE dependency; `plugin/` is the JUCE wrapper and interface.
Latency is 1024 samples at 44.1/48 kHz (reported to the host).

## Windows
Either push this folder to a GitHub repo (the workflow in `.github/workflows/build.yml` builds it and
attaches `Halodust-Windows` under the Actions run), or on a Windows PC with Visual Studio 2022, CMake and Git
run `build-windows.bat`. Copy `Halodust.vst3` to `C:\Program Files\Common Files\VST3\`.
