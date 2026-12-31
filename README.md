# BFK-3000

Single-knob 8-bank macro multi-FX plugin by **Relyea**.

BFK-3000 is a stereo audio effect with VST3, AU, and Standalone builds for macOS 11+ (universal `arm64` + `x86_64`). One DAW-automatable **BFK-3000 Macro** knob sweeps up to eight assignable FX banks. Each bank has an FX type, Min/Max bounds, invert, tempo sync, and bypass. Banks run in Series or Parallel, followed by a 7-band graphic EQ, output trim, and a safety limiter.

## Formats

- VST3
- Audio Unit (AU)
- Standalone

## Requirements

- macOS 11.0 or later
- CMake 3.22+
- Ninja
- Xcode command-line tools
- Optional: `ccache`

JUCE 8 is fetched automatically by CMake.

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
```

Artefacts land in `build/BFK3000_artefacts/Release/`.

The unit-test binary also writes an offscreen editor snapshot to `build/bfk-3000-ui.png`.

## Signal flow

1. Input trim and stereo input VU
2. Eight FX banks (Series `1 → 8` or Parallel sum with gain normalization)
3. 7-band graphic EQ
4. Output trim and stereo output VU
5. Lookahead brickwall limiter with ceiling and gain-reduction meter

When the **BFK-3000 Macro** knob is at 0%, the plugin is a transparent dry passthrough: unity gain, no EQ, no limiter, and untouched stereo width, phase, and L/R channel separation. Moving the knob off 0% and back to 0% crossfades smoothly.

## Factory presets

The original factory bank is Init, DJ Washout, Dub Space Throw, Industrial Crush, Lo-Fi Tape Melt, Riser To Drop, Stereo Collapse & Bloom, Glitch Breakdown, Sci-Fi Frequency Warp, Shimmer Cathedral, Acid Filter Sweep, and Parallel Chaos.

Additional factory presets are grouped as Shimmer, Filters, Dub, Drums, Guitars, Synths, Mono, Vocals, and Bass. The Bass group covers bass-guitar grit and dub sub, drum-and-bass reese/neuro/wobble sweeps, and acid/arpeggiated squelch macros. User presets are saved as `.bfkpreset` files and appear under User Presets in the preset menu.
