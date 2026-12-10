# Ribbon Harmony drawing conventions

## Controls

- Mood, Key and Length are indexed. Use the exact option order in the parameter map, a tick per available state, and `-132° + 264° × index / (count − 1)` for the index. Snap the hit gesture to the option. Keep the current text value and keyboard selection independent of the drawn pointer.
- Complexity uses a continuous arc over the same angular range. Map 0–100% to a normalized scalar; render the value arc beneath the pointer and cap. The Tension fader follows the layout endpoints and keeps its handle lighting fixed. Update the amount label independently of the inferred progression tension.
- Scale, Direction, Voicing and preset selection are accessible menus. Expose live roles and named actions. Keep a preset's arrow hit regions independent of the closed field. Use the six direction glyph files alongside the option names.

## Progression and state

- Map horizontal distances to beat durations. Draw slot borders and grid at actual beat boundaries. Center the tension sample per visible slot in time, keep curve interpolation within valid adjacent values, and label the estimate. An optional dashed target depends on an actual model target payload. Do not equate the target setting with a measured result.
- Place card numbers, symbols, functions, notes, durations and lock state at the positions illustrated in the assembled preview. To avoid truncating long accidentals or extensions, use an appropriate fallback type size and expose the complete spelling via slot focus and inspector.
- Selected outline, filled closed-lock glyph and playback position are three independent layers. Keyboard focus adds an ivory outer stroke; it never replaces selection. Actual playhead uses a thin beat line and triangular cap. Voice-leading links require an explicit engine voice assignment and can be drawn in the inspector using note positions.
- Display the compact chord inspector on demand. Apply note, inversion and duration edits as one reversible transaction. Duration handles operate in musical beat increments. When paging, show visible slot range and total count, retain stable selection, and bring it into view after keyboard navigation.
- Use a known-progress indicator only if the background job reports computable progress. Otherwise show a short Working label. Pending configuration, cancellation, failure, unavailable drag and actual export success have distinct text feedback. Use the normal button relief plus focus/pressed overlays described by the tokens.

These are render and integration specifications. The state SVGs are review fixtures with fixed content. The native editor supplies interaction, telemetry and audio or MIDI behavior.
