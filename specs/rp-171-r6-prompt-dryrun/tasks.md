# Tasks: Round 6 prompt dry-run (RP-171)

**Input**: spec.md, plan.md, research.md (findings F1..F17)
**Tests**: the validator is the test; each template-wide fix gets a validator check that fails on the defect.

## Phase 1: Setup

- [X] T001 Fetch origin/main and list its tree for existence checks (`git fetch`, `git ls-tree -r --name-only origin/main`)
- [X] T002 Record the pre-fix validator result and counts (178 features, 34 batches, 42 experiments) in specs/rp-171-r6-prompt-dryrun/status.md

## Phase 2: Foundational

- [X] T003 Dry-run the six sections against origin/main and the predecessor closure; record F1..F17 in specs/rp-171-r6-prompt-dryrun/research.md

## Phase 3: User Story 1 - every sampled prompt is agent-completable (P1)

**Independent test**: re-rendered sections no longer show F1..F17.

- [X] T004 [US1] F4/F10: add the `{main}` placeholder and the shared-output exception to P1, use `{main}/out/...` in EVIDENCE_ROOT and the holdout paths (docs/lab/round6/tools/build_proposal.py, r6_features.py, blocks/a10_recorded_llm.py)
- [X] T005 [US1] F5: add `--bin-root` to the experiment implement template in docs/lab/round6/tools/build_proposal.py
- [X] T006 [US1] F2/F3/F6: R6-003 source commit and Qt fields; runner and R6-230 tree check; CONFIGS configure/build commands; post-freeze build-input check (docs/lab/round6/tools/r6_features.py)
- [X] T007 [US1] F1: new feature R6-246 merging fix/r5-prompt-key-parser and recording the tempo decision; KEY_PARSER text names it (docs/lab/round6/tools/blocks/a10_recorded_llm.py, r6_features.py)
- [X] T008 [US1] F7/F8/F9/F11: R6-245 file count, hash format, brief-target schema, MGL docs, read list; R6-004 uses the schema (docs/lab/round6/tools/blocks/a10_recorded_llm.py, r6_features.py)
- [X] T009 [US1] F12: finalize step adding fixture-producer edges (docs/lab/round6/tools/build_proposal.py)
- [X] T010 [US1] F13: move engineering outputs from docs/lab/round6/ to docs/lab/engineering/rounds/round6/ in docs/lab/round6/tools/r6_features.py and blocks/*.py
- [X] T011 [US1] F14/F15/F16: field count from FIELDS, R6-072 predecessor, run_experiment.py in files (docs/lab/round6/tools/blocks/a9_agent_session_harness.py)
- [X] T012 [US1] F17: R6-090 optional-entry text (docs/lab/round6/tools/blocks/a1_evidence_pipeline.py)

## Phase 4: User Story 2 - template-wide defects caught by the validator (P2)

**Independent test**: each new check fails on the pre-fix render (or a planted defect) and passes after.

- [X] T013 [US2] Add checks for F4, F5, F12, F13, F14 and the F1/F2 consistency checks in docs/lab/round6/tools/validate_round6.py
- [X] T014 [US2] Plant each defect once in a scratch copy and confirm the check reports it (no repo change)

## Phase 5: Polish

- [X] T015 Re-render with `python -I docs/lab/round6/tools/build_proposal.py`; run `python -I docs/lab/round6/tools/validate_round6.py` until 0 errors
- [X] T016 Write specs/rp-171-r6-prompt-dryrun/status.md (findings, fixes, checks, counts, `git status --short`, checklist count 0)

## Dependencies

Phase 1 -> 2 -> 3 -> 4 -> 5. Within Phase 3, T004-T012 touch overlapping generator files and run in order.

## Phase 6: Extra scope from the lead

- [X] T017 RP-169 U1-U7, `--version --json` on every CLI, byte-stable JSON, unified exit table, Qt deployment and PATH (docs/lab/round6/tools/r6_features.py, blocks/a0_studio_cli.py, blocks/a9_agent_session_harness.py, r6_experiments.py, build_proposal.py)
- [X] T018 RP-168 claims-code alignment: theme T32, R6-247, R6-248, folds into R6-008/044/047/056, Round 5 premises updated (docs/lab/round6/tools/blocks/a11_claims_alignment.py, r6_features.py, r6_themes.py, blocks/a6_cost_critique.py)
- [X] T019 RP-170 stable goldens R6-249 and RP-167 process tooling R6-250 with early-batch priority and finalize_goldens (docs/lab/round6/tools/blocks/a11_claims_alignment.py, build_proposal.py)
- [X] T020 Validator checks for experiment CLI step owners and the early features; planted-defect verification; re-render; 0 errors (docs/lab/round6/tools/validate_round6.py)
