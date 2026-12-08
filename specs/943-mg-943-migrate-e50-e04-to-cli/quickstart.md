# Quickstart: validating MG-943

Prerequisites: M1 framework and MG-942's shared R1/R8/T005 on the branch; MG-913 corpus commands, G7a/G7b, G1 on main.
Build slot only; this planning step is doc-only.

1. `mg_evidence entry describe --entry E50|E04 --json`: constants and old values; only the listed names overridable.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e(50|04)$"` through the build token: pinned (four arms,
   repairer pin, refused planting excluded from the primary, related pairs never negatives), refusal, key-presence and
   failing-verdict cases.
3. `ctest ... -R "^research\.r6_e(50|04|32)$"`: old tests on the oracle export (load path only).
4. `mg_evidence equiv run --entry E50 --inputs synthetic` and `--entry E04 --inputs dev|planted` with `--dev-bin`;
   reports equivalence/e50.md and e04.md, including the E04 pre-run-row gap (research S8).
5. `freeze --check` OK; frozen text unchanged. Never `--bin-root`, registered inputs, the R6-004 songs or the holdout;
   prune out/r6-holdout before any search under out/.

## Implementation record (2026-12-07, slot 1)

- Oracle revision: 19d282eb1d8c339f3a994fb4cb1cc9d2f7f16ffa (main before the M5 rewrites, the same export revision as
  MG-942); CTest fixture `evidence.r7_oracle_e50`; `research.r6_e50` loads the oracle through MG_R7_ORACLE.
- Divergence (T001): MG-913 (`corpus census|read`) was not on main when the group started (it reached main at
  c4cffbeea, the G6 merge, after E50 was done), so E04 (T006, T009 and its parts of
  T011-T021) is parked: the old Python stays the E04 analysis and the oracle of nothing yet. T003/T004 (the
  `inputs_read` envelope) serve only E04's studio-written files and are parked with it. E50 is complete (research.r7_equiv_e50: 109 checks OK; research.r6_e50 on the oracle).
- Reversible lead decisions: E50's stages are `catalog`, `codes`, `seed --code C`, `reachable --code C` and `items`
  (the call plan depends on recorded replies; the stages answer each question so the step list holds no logic); the
  `reachable` stage writes the song candidates only when the example is kept (the old flow wrote them only then); a
  refused recorded read refuses the analysis with exit 7 (as E32: the call plan depends on every call); a call with no
  envelope keeps the old defaults (empty catalog, empty registry), an envelope missing a required key exits 5.
- Equivalence harness: tests/r6/e50/test_e50_entry.py (Python harness over the old simulator, following main's E59 and
  MG-942's E32 pattern, instead of the planned tests/evidence/entries/equiv_entry.cmake inputs folder; the simulated
  replies are recorded as MG-909 files per run, so no input folder is checked in). S (three dev songs) is replaced by
  the bounded real-binary dry run of old and new through the runner on two dev songs and three codes.
