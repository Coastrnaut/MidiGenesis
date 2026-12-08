---

description: "Task list for MG-950 mg_evidence run-all"
---

# Tasks: `mg_evidence run-all` with its stage journal and `--resume` (MG-950)

**Input**: Design documents from `specs/950-mg-950-mg-evidence-run-all-journal/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/run-all-cli.md, quickstart.md

**Implement gate (pipelined)**: implementation starts only after these are on main:
- MG-951 and MG-952 (entry runner and rendering, this group);
- MG-910 (bundle writer, group G2);
- MG-915 and MG-916 (G6);
- MG-905 (G7b);
- MG-930..934 (M1).
MG-908 is already on main. Before implement, `git merge main`.

**Tests**: requested by the spec (FR-014..FR-016, SC-001..SC-005). Development, synthetic and planted inputs only.
Never `--bin-root` without `--dry-run`, never out/r6-holdout (prune it before any find or grep under out/ or the
repository root).

## Phase 1: Setup

- [X] T001 Add journal.cpp, runall.cpp and runall_commands.cpp to tools/evidence/CMakeLists.txt (mg_evidence_lib), register `run-all` in tools/evidence/commands.cpp, and keep the deferred mg_assert_qt_free(mg_evidence) guard (FR-013)
- [X] T002 [P] Add docs/cli/schema/evidence-run-all.schema.json covering the plan (midigenesis.r6.evidence_plan.v1), summary (midigenesis.r6.evidence_summary.v1), stale_journal and resume (midigenesis.r6.resume.v1) documents inside the mg.evidence.cli/1 envelope (FR-010)

## Phase 2: Foundational

- [X] T003 Implement in tools/evidence/journal.h and tools/evidence/journal.cpp: `atomic_write` (temporary file `.<name>.tmp`, flush, replace, kill point `atomic:<name>` before the replace), the kill-point hook (`N label` lines, `PAUSED N label` at `--test-pause-at`, then a 900 s sleep), `checksum` = sha256(canon_json(record without checksum)), `stage_inputs` = sha256(canon_json({stage, base, upstream})) and `outputs_of`, byte-equal to scripts/experiments/evidence.py:417-445 and 733-840 (FR-006, FR-008)
- [X] T004 Implement the Journal class in tools/evidence/journal.cpp: read (a torn last record is dropped with a deviation and the journal rewritten atomically; a damaged earlier record gives stale), take, append (point `start:`/`done:` first; record fields seq, event, stage, inputs_sha256, plus outputs sorted and status on done; fsync), reuse (no completion record / inputs differ / output missing / output sha256 differs / unlisted file, unless verify is off) and rerun, with the resume record fields of data-model.md (FR-007)

## Phase 3: User Story 1 - run every registered entry (P1)

**Goal**: plan and run-all equal evidence.py. **Independent test**: the dry-run plan of the 42 entries and the planted
42-entry root compare identical.

- [X] T005 [US1] Implement `plan` in tools/evidence/runall.cpp over the MG-908 registry library (order by Kahn's algorithm with the ready set by entry number, `--only` with transitive predecessors, decisions entry_hash_mismatch / not_run cost class / blocked / reuse / run with evidence.py:347-382 reasons, reuse through current_key and reuse_check, the evidence-build record through MG-916) (FR-002)
- [X] T006 [US1] Implement `run_all` in tools/evidence/runall.cpp: output folder rules (head-based default name under out/r6-pipeline, not-empty refusal 3, empty journal touched), run.log notes, the plan stage, preflight through the MG-908 selfcheck library with the blocking rule, waves of at most `--jobs` entries, the per-entry journal reuse or re-run with folder removal, child `mg_evidence run --entry Exx --root ROOT --out RUN/E-NN <bins> [--clock T] [--python EXE]` through the proc helper with a 7200 s timeout and runner.log = stdout + "\n--- stderr ---\n" + stderr, the summary stage (postflight, outcome rule, counts), and the bundle stage through the MG-910 bundle writer (FR-003, FR-004, FR-005, FR-009)
- [X] T007 [US1] Add an optional kill-point callback to the MG-910 bundle writer in tools/evidence/bundle.h and tools/evidence/bundle.cpp, inert when not set, firing `bundle:mid` at the position of evidence.py:541, and pass the journal hook from run_all (FR-008, analyze A1)
- [X] T008 [US1] Implement the entry status in tools/evidence/runall.cpp as evidence.py summarize_status, plus the condition 10 census of plan.md: result.json `outcome` required, `reason` optional (absent means null), manifest.json `songs` required. A missing required key gives status failed with reason `missing_key: <key> in E-NN/<file>` and exit 5 after the summary. A runner start failure gives status failed with reason `runner start failed: <detail>` (FR-011, FR-012)
- [X] T009 [US1] Register `run-all` in tools/evidence/runall_commands.cpp with the option set and usage rules of contracts/run-all-cli.md (texts from evidence.py:4097-4180; a failed registry check prints that document with schema evidence_summary.v1 and entries_run 0, exit 0), the interpreter rule (`--python`, else MG_EVIDENCE_PYTHON, else `python` on PATH, never written to a run file), evidence.py's document bytes on stdout without `--json`, and the envelope with `--json` (FR-001, FR-010)
- [X] T010 [P] [US1] Extend tests/r6/pipeline/orchestrator/pipeline_plant.py with a mirror plant: one synthetic row per registry id with the registry's dependencies (E26 "*", E39 contrast, E63 after E57), synthetic entry texts, and stand-in analyses giving support, null, not_estimable and not_run. Add switches for one planted technical failure and one planted failing predecessor. No provider and no R6-004 song (research R5)
- [X] T011 [US1] Write tests/evidence/runall/run_all.cmake (evidence.r7_run_all):
  - Row O1: the `--dry-run` plan of the repository's registry from evidence.py and from mg_evidence, compared byte for byte.
  - Row O2: the mirror plant run in development mode by both tools with `--clock` fixed and folder `run`, compared with `mg_evidence equiv` (plan, stage sequence, statuses, journal records after the declared fields, manifests).
  - Planted cases: a technical failure, a missing predecessor, and a missing required runner key (expected: exit 5, `missing_key`; a declared difference).
  - Print `r7_run_all: OK` only when every comparison is identical. Include one planted extra difference that the comparison must report, and one planted failing verdict that must make the internal check fail (FR-014, FR-015, SC-001, SC-002, SC-004).
- [X] T012 [US1] Register evidence.r7_run_all in tests/evidence/CMakeLists.txt inside `if(Python3_EXECUTABLE AND TARGET mg_evidence AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core)` (the Qt-free core build lacks the studio CLI), with LABELS evidence, TIMEOUT 1800, ENVIRONMENT QT_QPA_PLATFORM=offscreen and PASS_REGULAR_EXPRESSION "r7_run_all: OK" (FR-015, SC-005)

## Phase 4: User Story 2 - resume a killed run (P1)

**Goal**: kill and resume give the uninterrupted outputs with no stage run twice. **Independent test**: the kill-point
census over both tools.

- [X] T013 [US2] Add a `--tool python|evidence` switch (default python) to tests/r6/pipeline/resume/resume_common.py, with the mg_evidence path from an `--evidence EXE` argument. Kill the process tree with taskkill /F /T on Windows and the process group on Linux. Keep every existing assertion (FR-016)
- [X] T014 [US2] Make tests/r6/pipeline/resume/test_journal_resume.py and test_journal_kill_points.py run their unchanged cases once per tool, comparing each tool's final content root with that tool's uninterrupted run and with the other tool's, and print their existing OK line only when both passes are ok (SC-003)
- [X] T015 [US2] Pass `--evidence $<TARGET_FILE:mg_evidence>` to governance.r6_journal_resume and governance.r6_journal_kill_points in tests/r6/experiments.cmake, keeping names, labels, RUN_SERIAL, timeouts and pass expressions. Where mg_evidence or midigenesis_ws is absent, keep the Python-only form (FR-016)
- [X] T016 [US2] Add the planted torn last record, damaged earlier record (stale_journal) and unlisted entry file cases to tests/evidence/runall/run_all.cmake for both tools (SC-004)

## Phase 5: User Story 3 - equivalence record (P2)

- [X] T017 [US3] Write specs/950-mg-950-mg-evidence-run-all-journal/equivalence.md with the inputs and their classes (D, S, P), the per-field verdicts from `mg_evidence equiv`, the planted cases with the verdicts of both tools, the condition 10 list of every old silent default (`(res or {}).get(...)`, `(man or {}).get("songs")`) as required or optional, and the condition 5 raise map (FR-011, FR-012, FR-014)
- [X] T018 [US3] Add the path-map rows to docs/lab/round6/experiments-path-map.md: evidence.py run_all, plan, Journal, run_entry, summarize_status and atomic_write, each to `mg_evidence run-all` with the commit and test names. Declare the 5.3 code-identity fields before merge (runner.log stderr only if it differs). Add the run-all part of the orchestration section in docs/lab/engineering/rounds/round7/equivalence/orchestration.md (FR-014)

## Phase 6: Polish

- [X] T019 Run the governance tooling_portable, test_honesty and qt_free checks, then build and run `ctest -R "^(evidence\.r7_run_all|governance\.r6_journal_resume|governance\.r6_journal_kill_points)$"` through the build token, below-normal priority, -j 8; then tick the tasks (SC-005)

## Dependencies

- T001-T004 come before every story. US1 (T005-T012) comes before US2 (T013-T016), which needs a working run-all.
  US3 needs US1 and US2.
- [P]: T002 alongside T003/T004; T010 alongside T005-T009.

## Implementation Strategy

MVP: US1 (plan parity, then the planted run). Then US2's kill-point census, then the equivalence record. One commit
per logical unit, with the WIP committed after each task.

## Implementation notes (MG-950 implement, lead-reversible decisions)

- T001/T009: the `run-all` registration lives in tools/evidence/runall.cpp (no separate runall_commands.cpp).
- T007: the kill-point hook is a process-wide callback in tools/evidence/files.cpp (atomicWrite fires
  `atomic:<name>`, the bundle writer fires `bundle:mid` before its zip write), inert until `--test-pause-file`.
- T010/T011: row O2 uses the MG-786 planted fixture root (E81..E87) rather than a 42-row synthetic mirror, and the
  check is tests/r6/r7/run_all_check.py (evidence.r7_run_all) rather than a CMake script; the missing-key case uses the
  test-only `--test-runner`. See equivalence.md.
- T014: tests/r6/runner/plant.py commits planted git roots with fixed dates, so both tools' planted roots share one
  driving commit and their content roots can be compared.

## Phase 7: Convergence

- [X] T020 Start each entry runner through `mg_evidence_poll exec --spec` with a 7200 s timeout (the launch spec gains an optional `stderr` file so runner.log keeps evidence.py's stdout/stderr layout); a timeout gives runner_exit null and `runner timeout`; add a planted timeout case (test-only `--test-entry-timeout`) to evidence.r7_run_all per FR-004 (contradicts)
- [X] T021 Bring SC-002 in line with the recorded O2 decision (the MG-786 planted root E81..E87 covering every status and decision, with the 42-entry registry covered by the O1 plan comparison) and record it in the implementation notes per SC-002 (partial)
- T020 (convergence): the entry child starts through `mg_evidence_poll exec --spec` (launch spec and output files in a
  temporary folder outside the run folder); the poller's exec spec gained an optional `stderr` file so runner.log keeps
  evidence.py's layout. `--test-entry-timeout S` is test only.
- T021 (convergence): SC-002, US1 scenario 2 and the planted-root assumption now name the MG-786 root E81..E87; a stale
  registry hash case was added to O2 so entry_hash_mismatch is compared too.
- Targeted tests after the final `git merge main` (owner rule 2026-12-07, no full Release ctest): the feature tests, ^governance\., ^docs\., ^evidence\. and ^research\.r7_ through the test token; governance.r7_corpus_single_reader failed on main's merged entry harnesses and is fixed on main by 28f745004 (picked up at the lead's merge); evidence.r7_endpoint_poller's bound-only sweep misses under below-normal load (passes run directly; its self-test path is unchanged).
