# CHORD ARCHITECT · Ribbon Harmony

JUCE source project and complete Ribbon Harmony artwork package for D.A PRODUCTION. The source targets Windows x64 VST3 and macOS universal Audio Unit. The approved visual source is the [refined reference](References/Review/chord-architect-ribbon-harmony-refined.png), generated at 1585 × 992. The assembled 3× and 5× plates were rendered independently from scalable artwork at 2304 × 1440 and 3840 × 2400. Visual differences are recorded in the [QA report](QA/visual-qa-report.md).

## Compile the plugin

The archive root contains `CMakeLists.txt` and `.github/workflows/build.yml`. Commit these files with all package folders at the root of a GitHub repository. The **CHORD ARCHITECT builds** workflow runs both build jobs on push, pull request or manual dispatch and uploads separately zipped plugin bundles after bundle checks and model tests.

The build requires CMake 3.22 or later, Git, and an internet connection to fetch [JUCE 8.0.8](https://github.com/juce-framework/JUCE/releases/tag/8.0.8). For an existing JUCE checkout or offline build, pass `-DCHORD_ARCHITECT_JUCE_PATH=/path/to/JUCE` during configuration.

### Windows x64 VST3

With Visual Studio 2022 and the Desktop development with C++ workload:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --target ChordArchitect_VST3 chord-model-test
ctest --test-dir build -C Release --output-on-failure
```

Output: `build/ChordArchitect_artefacts/Release/VST3/CHORD ARCHITECT.vst3`. Install the entire VST3 bundle. This format is configured as an instrument with a basic internal audition tone and host-dependent MIDI output.

### macOS universal AU

With Xcode and its command-line tools:

```sh
cmake -S . -B build -G Xcode '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DBUILD_TESTING=ON
cmake --build build --config Release --target ChordArchitect_AU chord-model-test
ctest --test-dir build -C Release --output-on-failure
```

Output: `build/ChordArchitect_artefacts/Release/AU/CHORD ARCHITECT.component`. It is an AU MIDI effect (`aumi`) for an instrument track in a compatible host. For a local AU smoke check, copy the component to `~/Library/Audio/Plug-Ins/Components` and run `auval -v aumi ChAr DaPr`. Deployment signing and notarization are separate from these build jobs.

### Source scope and verification

The prototype includes rule-based seeded chord composition, the eight creative controls, a scrollable chord workspace, lock and selection, inversion and duration editing, undo/redo, session state, 50 factory setting variations, user preset load/save, local/host-synced MIDI audition, drag and explicit SMF export. Export is 4/4 at 120 BPM with fixed channel and velocity. Full manual per-note editing, release-grade harmonic analysis, detailed transport/host QA and binary validation are separate work. The native editor uses the independent artwork with runtime controls. See the [build verification record](QA/build-verification.md).

## Deliverables

| Location | Content |
|---|---|
| [Approved references](References/Approved/) | 3× and 5× assembled production plates |
| [Review reference](References/Review/) | Original approved ImageGen reference and its edit prompt |
| [Extremes](References/Extremes/) | 2-slot and 16-slot controls and display extremes, with SVG and 3× PNG |
| [Interaction states](References/Interaction-States/) | Direction, length, voicing, selection, transport, generation, inspector, preset and drag references |
| [Artwork](Assets/) | Independent clean plate, composite/material layers, transparent controls, optical layers, semantic glyphs and separate wordmarks |
| [Specifications](Specifications/) | Layout, design tokens, verified inventory, parameter/action settings, progression schema and sample, telemetry, workflow and MIDI integration |
| [QA](QA/) | Assembled previews, source comparison and file verification |
| [Tools](Tools/) | Reproducible vector authoring, raster rendering, specification generation and package checks |

## Native editor handoff

1. Load [layout.json](Specifications/layout.json) and use its 768 × 480 logical coordinates. Scale uniformly and choose 3× or 5× assets appropriate for the display. Start with the clean plate, then lay out branding, controls, chord cards and workflow buttons in z-order.
2. Use SVGs for simple iconography. For surfaces using SVG turbulence, filters or embedded images, use the delivered raster copy. Keep shadows, sockets and material caps fixed. Rotate the separate pointer around its manifest pivot. Use the specified fader travel endpoints for the tension handle.
3. Lay out text dynamically from font roles. Use real card data for symbols, functions, notes, durations and glyph state. At four chords, keep all four labels readable. At 8 or 16, scroll or page up to four proportional slots and preserve selection and locks by stable slot ID. Open the chord inspector at the edge of the selected card without adding a permanent keyboard.
4. Bind the eight stable parameter IDs to pending generation settings. Route controls such as Generate, Regenerate Selected, audition and export as commands. Publish immutable, validated progression snapshots. Derive displayed chords, auditioned notes and the exported MIDI file from the same revision.
5. Draw tension against beat positions from the committed harmonic model. The illustrated tension curve in the fixture is a design estimate. For actual playback, use the scheduler’s playhead and a separate marker. Hide activity when the source reports stopped or unavailable.

For fidelity sign-off, compare the compiled editor with the approved visual source at 640 × 400 and 960 × 600. [Visual drawing conventions](Specifications/visual-rendering.md)

## Rebuild

From the CHORD-ARCHITECT directory:

```text
node Tools/build-artwork.mjs
node Tools/build-specifications.mjs
node Tools/render-artwork.mjs
node Tools/verify-package.mjs
```

The raster tool uses Node.js and Sharp with SVG support. It detects the locally bundled Sharp installation, or uses an installed `sharp` module. Set `CHORD_ARTWORK_SHARP` to an explicit module path if needed. Install the project’s chosen font on the rendering machine for consistent metrics. The preview fixture contains hand-specified MIDI note data and settings for visual review. [Typography and licensing](Licenses/NOTICES.md)
