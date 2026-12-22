# MG-1405 run evidence

Slot 6, branch feat/r7-g047-mgl, Release (agent-ninja-release), 2026-12-22.

- core.brief.tempo_words: Passed (every preset: slow 60-80, fast 130-160, upbeat 110-130 on the ranges route; notes
  name word and range; the MG-2603 band unchanged; lab arm default = generate, "earlier" = MG-2603, "bands" refused;
  planted: the MG-2603 band on a new brief leaves a range for at least one preset).
- Changed expectations (tests/cli/CMakeLists.txt, old -> new):
  - cli.prompt_fields.tempo_slow: `the low end of preset lofi_hiphop, 60-84 BPM` -> `the 60-80 BPM range, preset lofi_hiphop 60-84 BPM`.
  - cli.prompt_fields.tempo_fast: `[0-9]+ BPM ... the high end of preset techno, A-B BPM` -> `1[3-6][0-9] BPM ... the 130-160 BPM range, preset techno A-B BPM`.
  - cli.prompt_fields.all_fields: `[0-9]+ BPM ... "upbeat": the high end of preset pop, A-B BPM` -> `1[12][0-9] BPM ... the 110-130 BPM range, preset pop A-B BPM`.
- Implement-time correction: the lab P-text arm keeps equal to `generate --prompt` (MG-2603 parity,
  cli.r6_studio_lab_commands), so its default is the ranges route and `tempo_words: "earlier"` re-runs a recorded
  prompt with the MG-2603 band (spec clarification 2, FR-005, SC-003 updated). Runs of record reproduce at their
  frozen revision.
