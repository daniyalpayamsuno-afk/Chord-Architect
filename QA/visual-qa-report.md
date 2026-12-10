# Ribbon Harmony visual QA

[Approved concept versus independent assembly](reference-comparison.png) · [640 × 400 preview](minimum-size-preview.png) · [Machine verification](file-verification.json)

| Check | Result | Evidence or finding |
|---|---|---|
| Approved source provenance | PASS | The exact 1585 × 992 edited ImageGen reference is in References/Review. Its digest appears in the verification report. |
| Production reference geometry | PASS | Direct renders from a 768 × 480 SVG composition produced exact 2304 × 1440 and 3840 × 2400 PNGs. The 960 × 600 and 640 × 400 previews retain the panel perimeter and the same aspect ratio. |
| Independent static and moving assets | PASS | Clean plate, ribbon, optical layer, sockets, caps, pointers, fixed shadows, fader elements, card frame, selection and glyphs are independent. Changing chord, control and transport fields are assembled separately. |
| Inventory and checksums | PASS | Verified all 80 listed asset files, including 46 SVGs and 34 PNGs. PNG dimensions and RGBA encoding were checked where listed. |
| Approved example session | PASS | Visual and fixture inspection show Am9, Fmaj7, Em7 and Am7, one bar each. Slot 1 is locked, 2 selected, and playback is stopped. The eight creative controls have the displayed reference values, with defaults listed separately. |
| Minimum-size visual inspection | PASS | At 640 × 400 the main labels, chord symbols, preset arrows, outline locks and Export MIDI were visible. Note names and secondary action text are the smallest content. Verify native type metrics and keyboard behavior in the editor spike. |
| Exact appearance versus the approved image | FAIL | Geometry, palette and hierarchy were preserved in the assembly, but the reconstructed wordmark uses editable system lettering, the ribbon highlight has a tighter edge and a different reflection profile, and the machined caps and button bevels have a different finish. Keep the approved source as the art target and compare the native mockup before final fidelity sign-off. |
| Host behavior, accessibility mechanics and real-time MIDI | NOT TESTED | The package contains visual state references and integration contracts. Native rendering, keyboard focus, transport, note cleanup, export, drag/drop, factory presets and host compatibility require the later engineering build. |
| Audio bypass, Mix and audio meters | NOT APPLICABLE | This design is a MIDI composition instrument. Its displayed curve is explicitly labeled as an estimated harmonic model. |

Review the reference comparison at equivalent scale. Typography, metal grain and ribbon reflections were reconstructed procedurally. The state SVGs are review fixtures with fixed content. The 8- and 16-slot references show the first four visible slots and a range indicator.
