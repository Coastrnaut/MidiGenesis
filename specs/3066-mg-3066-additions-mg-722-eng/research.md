# Research: MG-3066

## R1 Where the budget is checked
- Decision: before each metric x relation pair, after the skip checks (audio, no declaration), so pairs that would be
  skipped anyway keep their own reason.
- Rationale: runProperty cannot be interrupted safely mid-pair; a pair is the unit of a run row.
- Alternatives: inside the case loop of the harness (changes mg_core analysis code shared by other callers; rejected).

## R2 Clock
- Decision: std::chrono::steady_clock from the start of the census; a test-only function returning elapsed seconds
  replaces it in tests (set and cleared by the test).
- Rationale: monotonic, unaffected by `--clock` (which fixes time stamps, not durations).

## R3 Byte identity
- Decision: the `time_budget` key and any `time_budget` skip appear only when the option is given.
- Rationale: FR-005 and the MG-722 reproducibility promise.

## R4 Value range and refusal
- Decision: parseCount with 0..86400 and code `max_seconds` (studio.usage.max_seconds, exit 2), the same helper as --cases.
