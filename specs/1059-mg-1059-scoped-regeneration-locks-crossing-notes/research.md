# Research: MG-1059 scoped regeneration

## R1 Atomicity of the direct function
- Decision: build the result on a local copy and assign it to the input only after every check passes.
- Rationale: the current function mutates track by track, so a failure on the second track leaves the first changed
  (the studio and variant callers hide this with copy-on-success; the direct contract did not).
- Alternatives: validate-only-then-mutate (still exposed to a generator error midway); leave as is and document
  (rejected by FR-005).

## R2 Stored strategy resolution (edit.cpp:144)
- Decision: `resolveStoredStrategy` with three origins (explicit, recorded, role default) and the refusal
  `regen.unknown_stored_strategy` for a recorded but unknown engine.
- Rationale: R8F19-AC01 "no hidden replacement"; MG-1068 can later add a stable-id mapping inside the same function.
- Alternatives: keep the silent fallback with a log line (still hidden from the API caller); migrate ids now
  (MG-1068's scope).

## R3 Collision handling
- Decision: shorten the fresh note to the retained onset when >= 30 ticks remain, else leave it out; never touch
  retained notes; same rule between fresh notes; count every case.
- Rationale: R8F14 "avoid changing protected notes to make overlap disappear; refuse/choose eligible alternative";
  the SMF V3 overlap rewrite (MG-1038) would otherwise change what a reader pairs.
- Alternatives: refuse the whole regeneration on any collision (too strict for normal held notes); move the fresh
  note by an octave (changes the generator's line).

## R4 Lock grain
- Decision: note locks, region locks (notes kind, covering the track) and locked sections, all from core
  (`region_locks.h`), not from `orch::lockViolations`.
- Rationale: same grain as the workspace commit path (MG-655 scope_check) without a generators -> orchestration edge.
- Alternatives: call orchestration (new module edge, refused by `governance.r8_module_edges`).

## R5 Location text and module edges
- Decision: use MG-1054 `analysis::locateNotes`/`locationText` for refusal locations.
- Rationale: `generators -> analysis` is already a recorded edge in `tests/governance/r8/module-edges.tsv`; one format
  for every finding.
- Alternatives: format with `core/time.h formatPosition` (duplicate of the MG-1054 text rule).

## R6 Proposal acceptance
- Decision: core `ScopedProposal` + `ws::acceptScopedProposal` (workspace -> generators edge exists).
- Rationale: the service's compare-and-commit already refuses stale tokens and out-of-scope notes (MG-322, MG-655);
  reuse, not a second commit path (constitution: single mutable score).
- Alternatives: a proposal store in the workspace (MG-1072's candidate store work).

## R7 Independent evidence
- Decision: export base and result with the product writer, read both with `mg_oracle_smf --tuples` and `--spans`, and
  compare in a CMake script that never links product code.
- Rationale: R8F14-AC01 "independent event diff"; MG-1102 (later) may add a lock oracle reading the same files.
