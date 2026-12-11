# Source package verification

| Target or check | Result | Evidence |
|---|---|---|
| Windows x64 VST3 | NOT RUN LOCALLY | This Linux workstation cannot produce a native Windows VST3 bundle. The Windows GitHub job selects Visual Studio 2022 x64 and checks the compiled x86_64-win module before packaging. |
| macOS universal AU | NOT RUN LOCALLY | No macOS/Xcode environment is available here. The macOS GitHub job selects Xcode, builds an AU MIDI effect, verifies arm64 and x86_64 slices, and validates the bundle plist. |
| C++ composition tests | PASSED | Configured and built with CMake 4.5.1 and GCC 12.2; `ctest --output-on-failure` passed (1/1). |
| JUCE dependency | CHECKED | The pinned 8.0.8 release exists. The local Git transport could not connect to GitHub. A local JUCE checkout can be passed explicitly. |
| ZIP and graphics | CHECKED | The archive was checked against its embedded asset manifest and the current complete graphics package folders. Source, CMake and the hidden Actions workflow are included. |
| Host acceptance and signing | NOT RUN | VST3 scan and AU validation require the produced plugin bundles. Host routing, MIDI drag, signing and notarization remain unverified. |
