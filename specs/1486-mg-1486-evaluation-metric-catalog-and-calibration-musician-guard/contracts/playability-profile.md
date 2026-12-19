# Contract: playability profile (MG-1486)

`PlayabilityReport playabilityProfile(const Composition& song)` — read-only, deterministic, never fails.

- Parts: tracks whose role is not drums or percussion and whose channel is not 9, in track order.
- Instrument: `theory::instrumentInSong(song, role, program)` (the MG-618 rule); source `program`, `role default` or `tuning`.
- Polyphony finding for each note n (length > 0) where count{m of the part : m.start <= n.start < m.end} > maxPolyphony.
- Hand-span finding for each note n of a keyboard part where the sounding pitches at n.start need more hand groups
  (each group max - min <= span) than the instrument's hands.
- `std::optional<HandSpan> handSpanFor(const std::string& instrument)`: the table lookup.
- `std::string playabilityText(const PlayabilityReport&)`:
  - finding: `polyphony bar <b> beat <n>: <part> <name> (<measured> notes sounding, <instrument> plays <limit>)`
  - finding: `hand span bar <b> beat <n>: <part> <name> (needs <measured> hands of <span> semitones, <instrument> has <limit>)`
  - part: `<part>: <instrument> (<source>), polyphony <p>, hand span <h|not checked>`
  - totals: `polyphony findings: <p>, hand-span findings: <h>`
