---

description: "Task list for MG-954 mg_evidence reproduce"
---

# Tasks: `mg_evidence reproduce`: re-run everything on a build and compare (MG-954)

**Input**: Design documents from `specs/954-mg-954-mg-evidence-reproduce/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reproduce-cli.md, quickstart.md

**Implement gate (pipelined)**: implementation starts only after these are on main:
- MG-953 (clean room, `relTo`; this group);
- MG-950 with MG-951 and MG-952 (run-all, group OA);
- MG-911 (claims and tables render, group G2), MG-914 (experiments-file parser) and MG-916 (build check, group G6).
MG-907 and MG-910 are prerequisites of those. Before implement, `git merge main`.

**Split**: Part 1 is T001-T014 and T019-T021 (MG-954); Part 2 is T015-T018 (proposed MG-954b, predecessor MG-954). If the
lead takes the split, Part 2's tasks move with FR-009..FR-013 to the new folder in the amendment window.

**Tests**: requested by the spec (FR-018..FR-020, SC-001..SC-005). Planted roots with synthetic evidence-build records
only; never the repository's results, out/r6-holdout, its backup or the sealed briefs (prune out/r6-holdout before any
find or grep under out/ or the repository root). Committed fixtures never hold holdout path text; use `@HOLDOUT@`.

## Phase 1: Setup

- [X] T001 Add reproduce.cpp, reproduce_track.cpp and reproduce_commands.cpp to tools/evidence/CMakeLists.txt (mg_evidence_lib), register `reproduce` in tools/evidence/commands.cpp, keep the deferred mg_assert_qt_free(mg_evidence) guard (FR-017)
- [X] T002 [P] Add docs/cli/schema/evidence-reproduce.schema.json (midigenesis.r6.reproduce.v1 in the mg.evidence.cli/1 envelope, with `outcome` in {reproduced, differs, wrong_build}) (FR-007, FR-014)
- [X] T003 Move MG-907's `tolerance()` and the causes-file reader out of tools/evidence/equiv_compare.cpp into tools/evidence/equiv_classes.h with no behaviour change; evidence.r7_equiv_compare must still pass (research R1) — done: equiv_classes.h (inline; adds valueClassName() and readCausesFile() with notes, loadCauses unchanged on top), evidence.r7_equiv_compare passes

## Phase 2: Foundational

- [X] T004 Implement option parsing in tools/evidence/reproduce_commands.cpp: `--build-dir` (required, exit 2), `--root` (default the current directory), `--out`, `--track A|B|C`, `--causes FILE` (only with `--track`), `--json`; MG-907 `refusedPath` and MG-908 secret-like refusal on every path option; the default output folder `<root>/out/reproduce/<rev-parse --short=10 HEAD or nogit>-<n>` (FR-001, FR-002)
- [X] T005 Implement the run-of-record guard in tools/evidence/reproduce_commands.cpp: refuse (exit 2, "reproduce never writes over a run of record") an `--out` that is or lies under docs/lab/engineering/rounds/round6/results, docs/lab/engineering/rounds/round6/evidence-release, or a folder holding summary.json or journal.jsonl, checked on the folder and each parent (FR-008)

## Phase 3: User Story 1 - re-run and compare (P1, Part 1)

**Goal**: reproduce-report.json equals evidence.py's. **Independent test**: the MG-823 planted root, old vs new.

- [X] T006 [US1] Implement the `Compare` walker in tools/evidence/reproduce.cpp exactly as scripts/experiments/evidence.py:2191-2237: sorted dict keys; TIMING_KEYS and `stages` keys ending in _s or _ms counted and listed when different; REPRODUCE_VOLATILE keys (MG-910 volatile keys plus driving_commit minus timing keys) and clean_tree `detail` counted as volatile; a key on one side noted with `<absent>`; lists by length (`<path>.length`) then element tagged by `step`; volatile ISO/absolute-path string pairs counted; values compared with type; `text` per line with CRLF normalised and E46 rows as timing (FR-005, FR-006)
- [X] T007 [US1] Implement `reproduce` in tools/evidence/reproduce.cpp: record read (no source_commit: exit 3 with evidence.py:2260's text), build folder (exit 3), classes block, MG-916 build check over sorted configurations (fail: wrong_build, first_difference null), non-empty out (exit 3), `mg_evidence run-all --rerun-all --bin-root DIR --out <out>/pipeline --root ROOT` through the proc helper (failure or no JSON: exit 3 with the stderr tail), summary `outcome` required (exit 5 naming the key), per-entry result.json and manifest.json compare in experiments-file order with `compared` counts (FR-003, FR-004, FR-005, FR-015, FR-016)
- [X] T008 [US1] Implement the shadow root and rendered comparison in tools/evidence/reproduce.cpp: copy the experiments file, frozen.json, claim-table rules, multiplicity registry, inventory and table specs plus re-run result.json and manifest.json; render through MG-911 (claim table when the inventory exists, tables when the specs exist); compare with the committed evidence-release files in evidence.py's order (claim-table.md first); list not_committed; a render exception exits 3 `error: shadow render: <what>` keeping the folder (FR-006, FR-016)
- [X] T009 [US1] Write reproduce-report.json in evidence.py's `dumps` form when the output folder exists, print it, exit 0 for reproduced and 5 otherwise; a write failure exits 3 `error: cannot write reproduce-report.json`; `--json` wraps it (FR-007, FR-014)
- [X] T010 [US1] Add a `--tool python|evidence` switch and an `--evidence EXE` argument to tests/r6/pipeline/reproduce/test_reproduce.py so each of the four cases runs once per tool, and print the existing OK line only when both passes are ok; refuse to run when the planted root resolves to the repository checkout (FR-018, FR-020, SC-002)
- [X] T011 [US1] Write tests/evidence/reproduce/reproduce.cmake (evidence.r7_reproduce): build the MG-823 planted root in the work folder, run both tools' reproduce on its own build, compare the reports with `mg_evidence equiv compare` declaring only the output folder name volatile (SC-001); the run-of-record guard (three refused `--out` folders, exit 2) and file hashes of the committed results and evidence release before equal after (SC-004); one planted failing verdict (an altered report byte the comparator must call different); log the comparison time (informational, plan performance goal); FAIL lines and `r7_reproduce: OK` only on a full pass (FR-019)

## Phase 4: User Story 3 - equivalence record (P2, Part 1)

- [X] T012 [US3] Write specs/954-mg-954-mg-evidence-reproduce/equivalence.md: inputs and classes (P: planted root, synthetic record, planted edits), per-field verdicts, the four scenarios with both tools' records, the condition 10 list of old silent defaults with classes, the condition 5 map, and the `--bin-root` on a planted root decision for research's confirmation (FR-015, FR-016, FR-018)
- [X] T013 [US3] Add path-map rows to docs/lab/round6/experiments-path-map.md (evidence.py Compare, shadow_root, reproduce, reproduce_main to `mg_evidence reproduce`, commit and test names), declare the volatile output folder name and any run-all stderr-tail difference before merge, and add the reproduce part of docs/lab/engineering/rounds/round7/equivalence/orchestration.md (FR-018)
- [X] T014 [US3] Register evidence.r7_reproduce in tests/evidence/CMakeLists.txt inside `if(Python3_EXECUTABLE AND TARGET mg_evidence AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET midigenesis)` with LABELS evidence, TIMEOUT 900, ENVIRONMENT QT_QPA_PLATFORM=offscreen, PASS_REGULAR_EXPRESSION "r7_reproduce: OK", FAIL_REGULAR_EXPRESSION "FAIL "; pass `--evidence $<TARGET_FILE:mg_evidence>` to the four governance.r6_reproduce_* tests in tests/r6/experiments.cmake only under the same targets, keeping names, labels, timeouts and pass expressions (FR-019, FR-020)

## Phase 5: User Story 2 - tracks and causes (P1, Part 2, proposed MG-954b)

**Goal**: reproduce-track.json follows reproduction-rules.md. **Independent test**: six planted track cases.

- [X] T015 [US2] Add docs/cli/schema/evidence-reproduce-track.schema.json (midigenesis.r7.reproduce_track.v1: track in {A, B, C}; label in {reproduced, reproduced_within_tolerance, failed, not_reproduced}; cause in {float_order, library_unspecified, toolchain_version, input_drift, unexplained}; artifact in {notes, smf, raw, result_category, result_number, manifest_input}) (FR-009) — done: docs/cli/schema/evidence-reproduce-track.schema.json (plus report_outcome, findings, out_of_scope, committed/rebuilt per mismatch; amendment 001)
- [X] T016 [US2] Implement tools/evidence/reproduce_track.h and tools/evidence/reproduce_track.cpp: read the finished report and both run folders; map each exact difference to its artifact row; add the note-hash, songs/index.csv sha256 (SMF) and raw.json comparisons; class and tolerance through equiv_classes.h (Track A and C: 0; Track B: section 2, audio out of scope); causes: float_order by the tool under Track B within tolerance, input_drift on a differing manifest input hash, cause-file entries (mg.evidence.equiv.causes/1; toolchain_version only under A; library_unspecified needs the call in its note; anything else exit 5), else unexplained; attribution of rendered lines (`| E-NN |`, `| ENN |`, `r6:num E-NN/`, else `rendered`); per-entry labels by reproduction-rules.md section 3; rules sha256 and report sha256 (FR-010, FR-011, FR-012, FR-012a, FR-013) — done: tools/evidence/reproduce_track.h/.cpp over the report, raw.json and songs/index.csv sha256 of both run folders; classes via equiv_classes.h; causes and labels per amendment 001
- [X] T017 [US2] Wire `--track` in tools/evidence/reproduce_commands.cpp: write reproduce-track.json, keep reproduce-report.json and stdout unchanged, exit 0 only when every label is reproduced or reproduced_within_tolerance, `--json` with `report` and `track` (FR-009, FR-012, FR-014) — done: --track/--causes in the reproduce command (reproduce.cpp; options stay in one file as Part 1), reproduce-track.json, exit by the track verdict, --json {report, track}
- [X] T018 [US2] Write tests/evidence/reproduce/tracks.cmake (evidence.r7_reproduce_tracks) and register it beside evidence.r7_reproduce: on the planted root, the six cases of User Story 2 (ratio within 1e-9 under B: within tolerance with float_order; outside tolerance: failed unexplained; same within-tolerance change under A and C: failed; changed category: failed; changed input hash: input_drift; library_unspecified in a cause file: not_reproduced, exit 5), reproduce-report.json byte-equal with and without `--track`, one planted failing verdict, `r7_reproduce_tracks: OK` only on a full pass (SC-003, FR-019) — done: evidence.r7_reproduce_tracks as tests/r6/r7/reproduce_check.py --tracks (amendment 001, item 1), six cases + report byte-equal + refusals + planted verdict, 51 checks OK

## Phase 6: Polish

- [X] T019 Confirm reproduction-rules.md, frozen.json, the files it pins, the deviation-log registration rows and scripts/experiments/evidence.py are byte-unchanged (`git diff --stat main -- <paths>` empty) (FR-020)
- [X] T020 Run the governance tooling_portable, test_honesty and qt_free checks (FR-017)
- [X] T021 Build and run `ctest -R "^(evidence\.r7_reproduce|evidence\.r7_reproduce_tracks|governance\.r6_reproduce_wrong_build|governance\.r6_reproduce_timing_tolerated|governance\.r6_reproduce_rebuilds|governance\.r6_reproduce_planted_difference|evidence\.r7_equiv_compare)$"` through the build token, below-normal priority, -j 8; then tick the tasks (SC-005)

## Dependencies

- T001-T005 before every story. US1 (T006-T011) before US3 (T012-T014). US2 (T015-T018) needs T009 (a finished
  report) and T003.
- [P]: T002 alongside T003-T005; T015 alongside T006-T011.

## Implementation Strategy

MVP: Part 1 (US1 then US3) lands and gates as MG-954. Part 2 (US2) follows as MG-954b if the split is taken, otherwise
in the same branch. One commit per logical unit, with the WIP committed after each task.

## Implementation notes (MG-954 implement, lead-reversible decisions)

- Split taken for this branch: Part 1 (T001-T002, T004-T014, T019-T021) is implemented; Part 2 (T003, T015-T018,
  FR-009..FR-013, the proposed MG-954b) is not started and stays open for the lead's amendment-window decision. T003
  (moving MG-907's tolerance reader to equiv_classes.h) only serves Part 2 and is left with it.
- T001/T004/T005/T009: one file, tools/evidence/reproduce.cpp, holds the port, the options and the run-of-record guard
  (no reproduce_track.cpp or reproduce_commands.cpp until Part 2). `--root` is not refusal-checked (the repository holds
  the fixture sets); refused paths exit 7 (R6-061 table). `--python` and `--runner` are passed through to the run-all
  child (declared). With `--json` the envelope result is `{"report": ...}`.
- T011/T014: the cases run end to end through both tools in tests/r6/r7/reproduce_check.py (evidence.r7_reproduce)
  instead of a reproduce.cmake script; the comparison is byte for byte after blanking `run` and the re-run side of
  timing values (both volatile by the spec's classes), stricter than `equiv compare`.
- T019-T021 (after the final main merge): the protected paths are byte-unchanged against main; ^governance\. ran
  (tooling_portable, test_honesty, qt_free pass); evidence.r7_reproduce, the four governance.r6_reproduce_* cases
  for both tools and evidence.r7_equiv_compare pass. evidence.r7_reproduce_tracks belongs to Part 2 (MG-954b) and
  does not exist on this branch.
- Part 2 (2026-12-08, branch feat/mg-954-959-parts-b): T003 and T015-T018 implemented in the same spec folder
  (the split's MG-954b work); decisions in amendments/001.md; evidence.r7_reproduce_tracks and evidence.r7_equiv_compare pass.

## Phase 7: Convergence

- [X] T022 Replace the tautological planted failing verdict of tests/r6/r7/reproduce_check.py `--tracks` with one that feeds a real track document whose library_unspecified entry is relabelled `reproduced` to the case's own label check and requires it to be reported per FR-019 (partial) — done: the real library_unspecified document relabelled reproduced must fail label_ok; evidence.r7_reproduce_tracks passes after the main merge
- [X] T023 Record Part 2 in specs/954-mg-954-mg-evidence-reproduce/equivalence.md (the "Part 2" section still says the track layer is not in this branch), add the `--track A|B|C [--causes FILE]` form and evidence.r7_reproduce_tracks to the path-map row of docs/lab/round6/experiments-path-map.md and to docs/lab/engineering/rounds/round7/equivalence/orchestration.md, and name `track` in docs/cli/schema/evidence-reproduce.schema.json's --json description per FR-018, FR-009 (partial) — done: recorded in amendments/001.md (equivalence.md is left as gated), path-map row, orchestration.md Part 2 paragraph, schema note
