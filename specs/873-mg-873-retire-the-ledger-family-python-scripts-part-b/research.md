# Research: MG-873

## R1 Caller inventory (git grep on the base commit, excluding specs/, evidence and archives)

- Run a part B script: `tests/ledger_cpp/bind_diff.cmake` (speckit_feature.py), `tests/ledger_cpp/baseline_negative.cmake`
  (`-DPARITY=ON` only, not registered), `tests/r6/process/planted.cmake` and `premerge_freshness.cmake` (premerge_check.py,
  `-DPYTHON=` passed by `tests/governance/CMakeLists.txt`), `merge_order.cmake`, `spec_frozen.cmake` (through planted.cmake).
- `tests/ledger_cpp/round_diff.cmake` (governance.round6_bootstrap): no Python side since MG-870; comments only.
- Name a part B script in printed text: `tools/ledger/baseline.cpp` (page header, STALE hint), `round.cpp` (amend-apply
  hint; plan-section header), `round_amend6.cpp` (three amend hints), `premerge.cpp` (help), `bind.cpp` (usage error).
- Docs: `scripts/README.md`, `docs/lab/engineering/README.md` (engineering-owned), `docs/lab/process/scripts-consolidation-plan.md`
  (process doc; updated with a "done" note), generated `docs/lab/engineering/rounds/round2/baseline.md`.
- Historical, unchanged: `.autonomy/ledger.json` records, `docs/lab/engineering/rounds/round6/*.json` amendment
  manifests, `round6-plan.md` (committed render), `tests/fixtures/records/**`, `tests/r6/process/test-names-before-split.txt`,
  research-owned `docs/lab/**` pages, archived round plans.
- `cmake/agent_slot.cmake` already defaults to `<mg_ledger>;premerge` (MG-869); `cmake/gate.cmake` names no part B script.

Decision: change exactly the files of the first three groups. Rationale: FR-002 (run or name) for code and guarded/engineering
docs; historical text keeps provenance (constitution VII).

## R2 Fixture normalization

- bind: root paths in plain, forward-slash and JSON-escaped forms → `@ROOT@` (existing `_mg_norm`); new start times →
  `@NOW@` (MG_LEDGER_NOW is fixed anyway, masking keeps the fixture independent of the constant).
- premerge planted: scratch path → `@SCRATCH@`, repository path → `@REPO@`, 40-hex and abbreviated (7..39) hex commit
  ids → `@REV@`, elapsed seconds → `x.x` (existing `_planted_mask`). Planted commits get new ids each run because commit
  times differ; masking is required. Alternative (fixed GIT_*_DATE) rejected: the drivers make several commits within
  one second and the ids would still depend on the order of planted writes; masking is simpler and robust.
- Cases whose CWD is the real repository: no fixture (FR-006).

## R3 baseline_negative

The registered test never ran Python (PARITY mode is opt-in); cases check exit code and expected line. Their defect lines
depend on which evidence files exist locally (`evidence-paths`), so no fixture; the parity run's verdicts go to the parity
record. Decision: delete the PARITY branch and its arguments.

## R4 bind create step

`mg_ledger bind` runs `.specify/scripts/python/create_new_feature.py`, `setup_plan.py` and `setup_tasks.py` through
`MG_PYTHON`. Spec Kit is vendored Python (allowed place). The driver keeps `-DPYTHON=` only for that and skips the four
create-step cases without it, as before.

## R5 Strings kept

`premerge_check check: OK` / `premerge_check: ERROR` (message format matched by agent_slot.cmake and tests) and the
plan-section header of the committed Round 6 plan render (compared byte for byte by later amendments) keep their text.
The deleted-script docs rule matches whole names with extension (`premerge_check.py`), so the bare prefix is not a
defect.
