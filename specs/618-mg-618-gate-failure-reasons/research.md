# Research: Gate failure reasons

All inputs are internal evidence (no external source needed; no source IDs consumed).

## R1 Range source
- **Decision**: resolve the instrument as the catalogued profile whose role AND program equal the track's; else the
  role default. Message names the source: `PROGRAM n` or `role default for <role>`.
- **Rationale**: same rule as the orchestrator's `resolveInstrument` ("program" then "role_default"), so the studio's
  orchestration view and the gate agree. Lab evidence: docs/lab/songs2/NOTES.md item 3 (gate ignored PROGRAM).
- **Alternatives**: match program across roles (rejected: a bass track with program 0 would get the piano range
  21..108 and silently widen the bass check); trust the REGISTER as the range (rejected: the acceptance says a register
  outside the instrument range must fail).

## R2 REGISTER
- **Decision**: the composition does not carry REGISTER, so callers that hold the plan (`mgl compile`) pass declared
  registers by track name; range reasons quote them. The range itself is the instrument range.
- **Rationale**: acceptance "a REGISTER inside the declared PROGRAM's instrument range passes and one outside fails
  naming the range used"; a D1 bass fails (26 < 28). Pre-compile register warnings belong to MG-619 lint.

## R3 Every error
- **Decision**: list every out-of-range note up to 32 per track, then one summary reason (count, lowest, highest).
- **Rationale**: docs/lab/mcp-trial.md item 4 (one error per run). Cap bounds a five-octave sweep (pop_bright_window
  lead swept 36..96).

## R4 Consistent track ids
- **Decision**: add `track` (name) and `track_index` (0-based position in `Composition::tracks`, the order of
  `score.summary`) to every `evaluate.gate` diagnostic; keep `track_id` (stable id) for compatibility.
- **Rationale**: docs/lab/mcp-trial.md item 4 / P7.

## R5 Surfaces
- **Decision**: `analyze` and `quality_report.json` add `hardGateReasons` only when the gate fails; `mgl compile`
  prints `gate: fail (N reasons)` plus one line per reason only when it fails; exit codes unchanged.
- **Rationale**: keeps passing outputs and fixture hashes byte-identical (reference_song_check, golden packages).
- **Studio**: no studio view displays gate results today (grep of src/app and src/studio); no GUI change.
