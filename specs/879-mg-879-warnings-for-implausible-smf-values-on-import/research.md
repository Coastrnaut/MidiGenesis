# Research: MG-879

- **Tempo range.** Decision: 10..1000 BPM inclusive. Rationale: F3-09 suggests 10..400 "or a documented range"; real
  music above 400 BPM exists (speedcore), and the bug case is 60,000,000 BPM. Alternative 10..400 rejected (false positives).
- **No clamping.** Decision: warn only. Rationale: the MG-879 entry says import keeps the file with no change beyond
  today; F3-09's clamp suggestion would change content and hashes. Alternative: clamp tempo; rejected.
- **Length.** Decision: bar of the last event > 1024 bars (MGL section limit). The 1800 s render limit is a render
  concern and would double-report; rejected as a second code.
- **Meter.** The reader already clamps numerator 0 to 1 and exponent > 6 to 6; the warnings name the original value
  and the value used.
- **MCP.** No MCP tool reads MIDI files or bytes (tools address projects by id); recorded in the spec Assumptions.
