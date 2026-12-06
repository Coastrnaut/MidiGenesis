# Research: reproduce

## R1 Placement
- Decision: a `reproduce` subcommand of evidence.py (the plan's Files list) rather than a separate reproduce.py.
- Rationale: owner rule (few Python files); the pipeline, renderers and volatile rules already live there.

## R2 Build check
- Decision: reuse the runner's `check_evidence_build` over every configuration of the record.
- Rationale: one definition of "the evidence build" (source commit, build type, /fp mode, Qt, compiler; never binary
  sha256); the preset is fixed by the configuration folder the record names.

## R3 Re-run
- Decision: run-all as a child process with `--rerun-all` and `--bin-root`.
- Rationale: the same path the evidence run took, including preflight and journal; `--rerun-all` stops a committed
  result from being reused, which would make the comparison trivially pass.

## R4 Re-render
- Decision: a shadow root holding the committed inputs plus the re-run results, rendered with the same functions.
- Alternatives: rendering into the real root; rejected because it would write committed files (FR-008).

## R5 Tolerance classes
- Decision: timing keys frozen in the script as listed in the clarification plus the runner's spellings; volatile keys
  are the bundle's VOLATILE_KEYS minus the timing ones, plus ISO-time and absolute-path strings (MG-791 rules).
- Rationale: a single volatile definition across bundle, clean-room and reproduce.
