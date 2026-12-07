# Tasks: Shared experiment helpers over `studio stats` and the recording step (MG-909)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/helpers.md
**Gate for implementation**: MG-899 and MG-900 on main (lead confirmation); `git merge main` before touching
scripts/experiments/run_experiment.py.

## Phase 1: Setup

- [X] T001 Merge main (MG-899/MG-900 present: `studio stats paired|proportion` in the catalog, tests/r6/stats/r7/captures/paired-*.json and proportion-*.json) and rebuild the slot Release (midigenesis_studio_core, midigenesis_ws, mg_evidence) through the build token
- [X] T002 Create tests/r6/r7/ and register `research.r7_helpers` (tests/r6/r7/test_helpers.py) and `research.r7_recording_step` (tests/r6/r7/test_recording_step.py) in tests/r6/experiments.cmake: `python -I`, label `research`, PASS_REGULAR_EXPRESSION `r7_helpers: OK` / `r7_recording_step: OK`, TIMEOUT 900, passing `--studio-core`, `--ws` and `--evidence` target files; only when those targets exist

## Phase 2: Foundational

- [X] T003 Add the module alias in scripts/experiments/run_experiment.py `main` (`sys.modules.setdefault("run_experiment", sys.modules[__name__])`) so an analysis importing `run_experiment` gets the running module
- [X] T004 Add `run_id` to Context (the songs run folder name, passed from Run) in scripts/experiments/run_experiment.py

## Phase 3: User Story 1 - shared statistics helpers (P1)

Goal: helpers that equal the old copies. Independent test: `research.r7_helpers`.

- [X] T005 [US1] Add `clean` and `write(ctx, name, obj)` (json.dumps(clean(obj), indent=1, sort_keys=True), `write_text(..., encoding="utf-8")`) to the helper block in scripts/experiments/run_experiment.py (FR-001)
- [X] T006 [US1] Add `S(ctx, *words, _config="release", _program="midigenesis_ws", _request=None, _timeout=300, **options)`: words, then `--name value` (underscore to hyphen; True bare flag; False/None left out; list/dict compact JSON); result when exit 0 and `ok` true, else None (FR-002)
- [X] T007 [US1] Add `paired_test`, `one_sample_test` (values minus mu) and `proportion_test`: write the input object to `stats-inputs/NNNN-<command>.json` (NNNN = the next studio call number), call `studio stats paired|proportion --data FILE` on `midigenesis_studio_core`, config `release`; test `sign` when `ctx.fallback_active` else `wilcoxon`; `hl` true by default; None options left out (FR-003, FR-004, FR-007)
- [X] T008 [US1] Add the views `one_sided_of`, `shift_of`, `mde_of` (value when `mde.reached`, else `mde.bound` with the note) and `tost_row_of(field, family, r)` (n = `tost.n`, raw = the TOST row) (FR-005)
- [X] T009 [US1] Write tests/r6/r7/test_helpers.py: a minimal Context on a temporary run folder with the slot binaries; the six planted difference lists (positive shift, no shift, negative shift, with zeros, with ties, too short to reach the power) compared field by field (canonical JSON) with the old e02 copies computed by stats.py (`one_sided` both branches, `shift`, `mde_at` value and note presence, `tost_row`); three proportion cases against the stats.py functions the MG-900 contract names; `S` returns None on a non-zero exit and on `ok` false; `write` bytes equal the e43 copy; an AST source check that the helper block imports no statistics module and calls no `stats.` function (and fails on a planted copy with one); pass line `r7_helpers: OK`
- [X] T010 [US1] Write tests/r6/r7/keys.txt (envelope `ok`, `result`, `error`, `code`; paired `method`, `p_greater`, `p_less`, `n`, `hl.estimate`, `hl.interval`, `hl.method`, `hl.zeros`, `mde.value`, `mde.reached`, `mde.bound`, `mde.note`, `tost.n`, `tost.estimate`, `tost.interval90`, `tost.equivalent`, `tost.outcome`; the proportion fields read) and check each key against the real MG-899/900 captures and the live results in test_helpers.py; a key absent from every real file fails (FR-012)

## Phase 4: User Story 2 - recording step (P1)

Goal: every studio call recorded and listed. Independent test: `research.r7_recording_step`.

- [X] T011 [US2] In `Context.studio`, after the attempt line: write stdout bytes to `recorded/call-NNNN.json` and append the listing line {run_id, call, seq, path, sha256, program, config, argv: [program, "studio", *shortened args], exit (int or "timeout")} to `recorded/index.jsonl` (canonical JSON, sorted keys); return values and attempt lines unchanged (FR-008)
- [X] T012 [US2] Add the `recorded_inputs` block {run_id, index ("recorded/index.jsonl" or null), index_sha256 (or null), count} to `Run.manifest`; no new top-level `_sha256` key (FR-009)
- [X] T013 [US2] Add `RecordedRefusal`, `read_recorded(run_dir, path, run_id)` (order: `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing`, `recorded.hash_mismatch`) and `Context.recorded(path)` appending `{kind: "technical_failure", source: "recorded_input", path, reason}` and returning None on refusal (FR-010)
- [X] T014 [US2] Add `call_log_difference(expected, listing)` returning None or {position, kind: extra|missing|reordered|changed, expected, actual} (FR-011)
- [X] T015 [US2] Write tests/r6/r7/planted_e93.py: a census analysis that calls `S("info", ...)` twice, `paired_test`, `proportion_test` and `write`, then reads its own recorded files back through `ctx.recorded` and returns a census result
- [X] T016 [US2] Write tests/r6/r7/test_recording_step.py: (a) MG-666 planted root with E93's analysis replaced by planted_e93.py and re-frozen, dry run `--dev-bin` seed 7 fixed clock: recorded files = `studio_calls` = listed lines, each file's sha256 equals the attempt line's `envelope_sha256` and json-loads to the envelope, manifest block count and index hash; (b) the five refusals on copies of that run folder (deleted listing, unlisted extra file, listing line copied from another run id, deleted file, edited file) each with its expected reason and technical-failure line; (c) planted extra and reordered calls reported by `call_log_difference` with position and kind; (d) `mg_evidence equiv run --entry E35 --old-rev <pinned baseline> --inputs dev --bin <slot Release> --seeds 7 --out WORK` verdict `identical` and equal `call` lines in both attempts.jsonl; pass line `r7_recording_step: OK` (FR-013, FR-014)

## Phase 5: Polish

- [X] T017 Run `ctest -R r7_` (both new tests plus the MG-906..908 tests), the r6 runner and pipeline tests that read manifests (`ctest -R "r6_(runner|pipeline|deviation|e35)"` as a simple `-R` per name) and governance/docs through the build token; fix findings (honesty reasons, temp leaks)
- [X] T018 Record the results (counts, verdict, baseline revision) in specs/909-mg-909-experiment-helpers-over-studio-stats/quickstart.md evidence notes and in the implement commit message

## Dependencies

- T001 gates everything (MG-899/900 on main). T003-T004 before T006-T016. US1 (T005-T010) and US2 (T011-T016)
  touch the same file, so they run in order; T015 needs T005-T008 and T013.

## Parallel opportunities

- T009/T010 (test files) can be written while T011-T014 are coded; T015 independent of T009.

## Implementation strategy

- MVP: US1 helpers with research.r7_helpers; then US2 recording with research.r7_recording_step.
