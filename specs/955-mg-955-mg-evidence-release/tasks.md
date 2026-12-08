---

description: "Task list for MG-955 mg_evidence release assemble/check"
---

# Tasks: `mg_evidence release assemble/check`: the release manifest and README (MG-955)

**Input**: Design documents from `specs/955-mg-955-mg-evidence-release/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/release-cli.md, quickstart.md

**Implement gate (pipelined)**: implementation starts only after these are on main:
- MG-953 (`relTo`) and MG-954 (reproduce, group OB);
- MG-910 (verify, `openBundle`, lineage write), MG-911 (family table, claim table, tables, drift), MG-912 (results
  registry), MG-916 (build record reader, CLI catalog page target);
- MG-950 with MG-951 and MG-952 (run-all, `atomic_write`, group OA).
MG-907 and MG-908 are already on main. Before implement, `git merge main`.

**Tests**: requested by the spec (FR-011..FR-013, SC-001..SC-005). Synthetic and planted inputs only (the MG-826 planted
root). Never the repository's results, the committed evidence release, out/r6-holdout, its backup or the sealed briefs
(prune out/r6-holdout before any find or grep under out/ or the repository root). Committed fixtures never hold holdout
path text; use `@HOLDOUT@`, replaced in a temporary copy. No git command, tag, upload or release anywhere.

## Phase 1: Setup

- [X] T001 Add release.cpp and release_commands.cpp to tools/evidence/CMakeLists.txt (mg_evidence_lib), register `release` in tools/evidence/commands.cpp, and keep the deferred mg_assert_qt_free(mg_evidence) guard (FR-010)
- [X] T002 [P] Add docs/cli/schema/evidence-release-manifest.schema.json (midigenesis.r6.release_manifest.v1, outcome in {assembled, assembled_with_findings, run_failed}, run.mode in {run, bin_root, dev_bin}) and docs/cli/schema/evidence-release-check.schema.json (midigenesis.r6.release_check.v1, outcome in {verified, defects}, defect codes in {incomplete, hash_mismatch, selfcheck_failed, claim_status_mismatch, holm_mismatch, reproduce_differs}) inside the mg.evidence.cli/1 envelope (FR-004, FR-005, FR-007)

## Phase 2: Foundational

- [X] T003 Implement option parsing and usage rules in tools/evidence/release_commands.cpp: actions assemble and check; the options of FR-001 including `--python` and `--json`; `--root` default the current directory; exit 2 "assemble needs exactly one of --bin-root, --dev-bin, --run"; MG-907 `refusedPath` and MG-908 secret-like refusal on every path option before any step (holdout, its backup, registered fixture sets) (FR-001, FR-007, FR-011)
- [X] T004 Implement `captured` in tools/evidence/release.h and tools/evidence/release.cpp: run a ported command's library entry with stdout and stderr captured; exit code, the first JSON document on stdout (or null) and the last stderr line; a Fail becomes its code with `error: <text>`; an unexpected exception becomes exit 3 with `internal: <what>` (declared difference); `scrub` replaces both root spellings with `<root>` (evidence.py:2673-2687, 2782-2785) (FR-002, FR-003, FR-009)
- [X] T005 Implement the condition 10 readers in tools/evidence/release.cpp for every key of the plan census: required keys exit 5 naming the key and the file; optional keys keep evidence.py's default exactly (`{}`, null, "missing", "not_run", "not in the run") (FR-008)

## Phase 3: User Story 1 - assemble (P1)

**Goal**: release-manifest.json and README.md equal evidence.py's. **Independent test**: both tools assemble from the
same planted run folder; manifest, README and outputs compared old vs new.

- [X] T006 [US1] Implement `studioProgram`, `tableList` and `releaseRows` in tools/evidence/release.cpp, line for line with evidence.py:2690-2744 (registry order; result re-run|reused|not_run; the reason rules; not_estimable reason; MG-912 `resultsBuild`, MG-914 table specs, MG-910 `openBundle`) (FR-004)
- [X] T007 [US1] Implement `releaseAssemble` in tools/evidence/release.cpp: the docs/lab/paper refusal (exit 2, evidence.py's text), registry load, work folder `out/r6-release/<UTC stamp>`, `--run` missing exit 3; run-all as a child `mg_evidence run-all` (7200 s); the run_failed document; the of-record rule and result copy; the steps verify, claims holm, claims table, tables, lineage (release-table-list.json in the run folder), reproduce (MG-954, or the not_run reason), cli-reference (MG-916 catalog page target, 600 s, cli.md copied when `--out` is not the committed release), drift-check (drift.json), citations (`<python> -I scripts/experiments/citations.py ...`, 900 s, interpreter `--python`, else MG_EVIDENCE_PYTHON, else `python`, never recorded; citations.json); the manifest in evidence.py:2858-2889 key order, the findings rule, atomic writes of release-manifest.json and README.md (a write failure exits 3 `error: cannot write <name>`); no git command (FR-002, FR-003, FR-004, FR-006, FR-009)
- [X] T008 [US1] Implement `readmeMd` in tools/evidence/release.cpp byte for byte with evidence.py:2748-2770, keeping evidence.py's command lines (FR-004)
- [X] T009 [US1] Add a `--tool python|evidence` switch (default python) and an `--evidence EXE` argument to tests/r6/release/test_release.py; each scenario (complete, verify, reuse) runs once per tool and prints its existing OK line only when both passes are ok (FR-013)
- [X] T010 [US1] Write tests/evidence/release/release.cmake (evidence.r7_release) part 1: plant the MG-826 root in the work folder through the existing plant, run the pipeline once, then assemble with both tools from that same `--run` folder into separate `--out` folders and from `--dev-bin`; compare manifest, README and every listed output with `mg_evidence equiv compare`, declaring only the plan's volatile fields; the 4 planted assemble failures of SC-003 (no summary, no bundle, two sources, `--out` under docs/lab/paper), each old vs new; the planted root's refs (`show-ref`, read by the harness, not the tool) before equal after (SC-001, SC-003, SC-004)

## Phase 4: User Story 2 - check (P1)

**Goal**: check gives evidence.py's defects in order. **Independent test**: the six planted check cases.

- [X] T011 [US2] Implement `releaseCheck` in tools/evidence/release.cpp in evidence.py:2896-2964 order: manifest missing exit 3, incomplete (registry order then unregistered sorted), bundle missing exit 3, bundle hash, verify (an unreadable zip gives `unreadable`), roots present in the zip, outputs sorted, selfcheck_failed, claim statuses and Holm values recomputed with MG-911 `claimTable` and `familyTable`, reproduce_differs; findings block (FR-005)
- [X] T012 [US2] Add to tests/evidence/release/release.cmake part 2: the 6 planted check cases of SC-002 (a missing output, an altered output byte, a missing entry, an unregistered entry, a bundle hash mismatch, a claim status mismatch) on copies of the assembled release, old vs new; one planted failing verdict (an altered manifest byte the comparator must call different); FAIL lines and `r7_release: OK` only on a full pass (FR-012, SC-002)
- [X] T013 [US2] Register evidence.r7_release in tests/evidence/CMakeLists.txt inside `if(Python3_EXECUTABLE AND TARGET mg_evidence AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET midigenesis)` with LABELS evidence, TIMEOUT 900, ENVIRONMENT QT_QPA_PLATFORM=offscreen, PASS_REGULAR_EXPRESSION "r7_release: OK" and FAIL_REGULAR_EXPRESSION "FAIL "; pass `--evidence $<TARGET_FILE:mg_evidence>` to the three governance.r6_release_* tests in tests/r6/release/release.cmake only under the same targets, keeping names, labels, timeouts and pass expressions (FR-012, FR-013, SC-005)

## Phase 5: User Story 3 - equivalence record (P2)

- [X] T014 [US3] Write specs/955-mg-955-mg-evidence-release/equivalence.md: inputs and classes (S: synthetic entries and evidence-build record; P: planted root, manuscript, release copies), per-field verdicts from `mg_evidence equiv`, the planted cases with both tools' verdicts, the condition 10 list of every old silent default as required or optional, and the condition 5 raise map (FR-008, FR-009, FR-011)
- [X] T015 [US3] Add the path-map rows to docs/lab/round6/experiments-path-map.md (evidence.py captured, studio_program, table_list, release_rows, readme_md, release_assemble, release_check, release_main to `mg_evidence release`), declare the volatile and code-identity fields before merge, and add the release part of docs/lab/engineering/rounds/round7/equivalence/orchestration.md (FR-011)

## Phase 6: Polish

- [ ] T016 Confirm frozen.json, the files it pins, the claim-table rules, the multiplicity registry, the deviation-log registration rows, scripts/experiments/evidence.py and scripts/experiments/citations.py are byte-unchanged (`git diff --stat main -- <paths>` empty); confirm tools/evidence/release*.cpp contain no git invocation and no network include; run the governance tooling_portable, test_honesty and qt_free checks; build and run `ctest -R "^(evidence\.r7_release|governance\.r6_release_(complete|verify|reuse))$"` through the build token, below-normal priority, -j 8; then tick the tasks (FR-006, FR-010, FR-013, SC-005)

## Dependencies

- T001-T005 come before every story. US2 (T011-T012) needs the assembled release from US1's harness, so T010 comes
  before T012; T011 itself can be written alongside T006-T008. T013 needs T010 and T012. US3 needs US1 and US2.
- [P]: T002 alongside T003-T005; T011 alongside T006-T008.

## Implementation Strategy

MVP: US1 assemble from `--run` (the manifest and README), then US2 check and the planted cases, then the equivalence
record. One commit per logical unit, with the WIP committed after each task. Estimate 2.5 h, no split.

## Implementation notes (MG-955 implement, lead-reversible decisions)

- T001/T003/T004: one file, tools/evidence/release.cpp (no release.h or release_commands.cpp). `captured` runs each
  ported step through the mg_evidence command table in-process (runCli) and records exit, first JSON document and last
  stderr line; an exit 1 (unexpected exception) becomes exit 3 `internal: <what>`. tables.h gained tableSpecEntries
  for the table list.
- T007: the cli-reference step is ported here (studio_catalog, render_cli_reference, write): research R3's "MG-916
  catalog page target" does not exist (cmake/regen_generated.cmake runs evidence.py cli-reference). Research R5 is
  corrected: evidence.py runs the read-only `git rev-parse HEAD` for run.source_commit, and the port keeps it; no
  stage, commit, tag, push, upload or release. `--runner` joins `--python` as a pass-through to run-all and reproduce.
  citations.py is the root's copy (declared). The C41 `release pins` action stays evidence.py's (added after this
  spec; follow-up).
- T010/T012/T013: the cases run end to end through both tools in tests/r6/r7/release_check.py (evidence.r7_release)
  instead of a release.cmake script; the citation step's exit and error and the citations block's reason and exit are
  blanked there (citations.py location, declared), `--dev-bin` compares outcome, rows, steps and mode.
- T016: frozen.json, the files it pins, the rules, the multiplicity registry, the deviation rows, evidence.py and
  citations.py are untouched by this branch; release.cpp's only process starts are run-all, the studio catalog,
  citations.py and the read-only rev-parse.

## Phase 7: Convergence

- [X] T017 Record the FR-006/FR-004 conflict (the oracle's read-only `git rev-parse HEAD` for run.source_commit, kept for manifest identity) as specs/955-mg-955-mg-evidence-release/amendments/001.md for the lead's amendment window per FR-006 (contradicts)
- [X] T018 Exit 5 naming the key and the file when family-table.json or claim-table.json exists but lacks a required key (`families[].members[].id`, `reasons[].id`, `reasons[].after`) per FR-008 (partial)
- T017/T018 (convergence): amendments/001.md proposes the FR-006 wording; releaseAssemble exits 5
  `missing_key: <key> in <file>` for the family- and claim-table keys of the plan census (evidence.py read defaults:
  declared, malformed inputs only).
