# Amendment 001: second read (lead, 2026-12-13 01:02)

- `melody.phrase` names `cadence_on_chord` in its provenance when on, and reports `first_end_reason` ("off", "moved",
  "already a chord tone", "no chord under it", "no chord tone within a fifth") beside `first_end_moved`.
- Tests: the core check's reason lines; `TestMcpMelody::phraseCadenceOnChord`. Written and compiled, not run.
