# Research: MG-974 harness conversion decisions

## R1 Subject of each converted test
- Decision: the command that owns the behaviour after migration, run as a subprocess (spec FR-004, FR-008a).
- Rationale: MG-965 removes corpus.py's moved parts, so a converted test that kept calling them would break; calling the
  migrated command keeps the test valid and the old expected constants apply because MG-913 gives corpus.py's documents.
- Alternatives: call corpus.py as a subprocess for everything (rejected: breaks at MG-965); link the corpus code
  (rejected: T1 round trip).

## R2 Holdout unseal and verify
- Decision: unseal through `python -I scripts/experiments/corpus.py holdout unseal` (retained until MG-965, T4); verify
  through `studio corpus holdout-verify --root <root>`.
- Rationale: MG-913 does not port the unseal (it runs only after MG-769); verify is ported with the same outcomes.
- Alternatives: keep corpus.py verify (reversible fallback named in the clarification; a question for research).

## R3 Counting rule for assertion sites
- Decision: each `self.assert*`, `self.fail`, `c.expect` and `c.check` call site counts once (228 in total); a loop over
  planted rows is one site but its map row lists each planted row it covers.
- Rationale: HA's map format counts sites; the holdout counts (15, 25) match the checklist's section 6.3 numbers.

## R4 E13 planted root
- Decision: use MG-970's C++ planted-root helper if it builds an entry root (real entry copied, frozen through
  `mg_evidence freeze write` as setup); otherwise write tests/r6/e13/e13_root.h/.cpp as a test-local planter with the same
  layout as entry_plant.py.
- Rationale: entry_plant.py stays for the 41 entry tests; HB owns the shared helper; no duplication if it fits.

## R5 Real recorded data boundary (research ruling)
- Decision: E13 converted checks read only the synthetic corpus; the census and critique tests keep their existing
  committed-census and committed-manifest equality on the local recorded evidence (an intermediate, not an E13 outcome)
  and skip as today when it is absent; their mutation cases use planted copies only.

## R6 Property and guard handling
- Decision: each registration keeps its current guard (`Python3_FOUND` block; the holdout and e13 tests also need the
  studio binaries, so they stay where `midigenesis` and `midigenesis_studio_core` targets exist) and its properties;
  the HA `props-snapshot` of main is taken after the last `git merge main` (chore C31).

## R7 Taxonomy pass condition
- Decision: keep exit-code judgement (no PASS_REGULAR_EXPRESSION today); the program prints
  `r6_mgl_mine_diagnostics: OK` / `... FAILED` as today and returns non-zero on any failed check; no honesty-reasons
  entry is needed for an exit-code-judged test (the file covers pass-pattern tests only).
