# Source package verification

| Target or check | Result | Evidence |
|---|---|---|
| Windows x64 VST3 | NOT RUN | This workstation exposed neither CMake nor a C++ toolchain. The Windows GitHub job selects Visual Studio 2022 x64 and checks the compiled x86_64-win module before packaging. |
| macOS universal AU | NOT RUN | No macOS/Xcode environment was available. The macOS GitHub job selects Xcode, builds an AU MIDI effect, verifies arm64 and x86_64 slices, and validates the bundle plist. |
| C++ composition tests | NOT RUN | The test target is included and wired to CTest in both jobs. |
| JUCE dependency | CHECKED | The pinned 8.0.8 release exists. The local Git transport could not connect to GitHub. A local JUCE checkout can be passed explicitly. |
| ZIP and graphics | CHECKED | The archive was checked against its embedded asset manifest and the current complete graphics package folders. Source, CMake and the hidden Actions workflow are included. |
| Host acceptance and signing | NOT RUN | VST3 scan and AU validation require the produced plugin bundles. Host routing, MIDI drag, signing and notarization remain unverified. |
