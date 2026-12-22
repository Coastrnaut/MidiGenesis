# Research: MG-2830

## R1 Denominator basis
- Decision: note-duration ticks of tracks whose role is not drums or percussion (the MG-889 loop), reported as integers.
- Rationale: it is exactly what the existing `pc_histogram` divides by; integers make the fixture exact on every platform.
- Alternatives: seconds (tempo map dependent, floating point), note counts (not "share of the duration").

## R2 Fixture form
- Decision: `tests/fixtures/lab/mg2830-p001-key-report.json` with `prompt_id`, `seed`, and per arm `total_ticks` and a list of tracks (name, role, program, ticks, fsharp_ticks); the prompt text itself is read from docs/lab/engineering/protocol/prompts/tuning.json.
- Rationale: one home for the prompt; the fixture pins the instruments and the denominator (AC-1).
- The values are produced once by the built binary and reviewed (the shares must already be below 0.01, as cli.r6_lab_arm_minor_mode shows overall).

## R3 Existing coverage
- cli.r6_lab_arm_minor_mode: overall F# share < 0.01 for A1 and A2, declared/stored D minor, notes-only D minor.
- cli.r6_lab_arm_key_report: the option changes only the key_report field (SMF hash equal), histogram sums to 1.
- Missing (this feature): denominator, instruments, per-instrument bound, fixture.
- T001 result (2026-12-21): no 'denominator' or 'pc_ticks' in the key report code or the lab tests (the only hits are meter denominators in evolution).
