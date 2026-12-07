# Tasks: `mg_evidence equiv` (MG-907)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/evidence-equiv.md, quickstart.md
**Tests**: requested (FR-014): `evidence.r7_equiv_compare`, `evidence.r7_equiv_refuses_registered`

## Phase 1: Setup

- [ ] T001 Add equiv_compare.cpp, equiv_export.cpp, equiv_run.cpp, equiv_report.cpp and refusals.cpp to mg_evidence_lib in tools/evidence/CMakeLists.txt
- [ ] T002 [P] Add the four schema files docs/cli/schema/evidence-equiv-compare.schema.json, evidence-export.schema.json, evidence-equiv-run.schema.json, evidence-equiv-causes.schema.json (FR-012)

## Phase 2: Foundational

- [ ] T003 Implement the refusal rules (holdout, `MidiGenesis-holdout-backup`, tests/fixtures/r6/holdout, tests/fixtures/r6/main, registered seeds from tests/fixtures/r6/manifest.json `run_seeds`, lexical normalisation, case-insensitive component match, nothing listed or opened) in tools/evidence/refusals.h and tools/evidence/refusals.cpp (FR-008, research D6)

## Phase 3: User Story 1 - compare (P1)

- [ ] T004 [P] [US1] Plant the run-folder pairs in tests/evidence/equiv/pairs/: identical, note-hash, count, category, sign, reason, missing-file, tolerance-in, tolerance-out, excluded-fields, type-change (SC-001, SC-002)
- [ ] T005 [US1] Implement the folder walk, the field classes and tolerances ("1e-9", "1e-7", statistic factor 10), the exclusions, the causes file, the verdict order and the first difference with `$.a[0].b` paths in tools/evidence/equiv_compare.h and tools/evidence/equiv_compare.cpp (FR-001..FR-005, FR-007 class I)
- [ ] T006 [US1] Register `equiv compare` in tools/evidence/commands.cpp, with `--out` written atomically
- [ ] T007 [US1] Capture the condition 9 real-shaped pair (a dev dry run of one entry with the slot binaries, run twice) into tests/evidence/equiv/real/ with capture.md (command, commit, sha256 per file), and list the special keys in tests/evidence/equiv/keys.txt (FR-013, research D7)
- [ ] T008 [US1] Write tests/evidence/equiv/compare.cmake: planted pairs, the real pair identical, key presence over the real files, repeat identity, `--json` envelope; register `evidence.r7_equiv_compare` in tests/evidence/CMakeLists.txt (FR-014)

## Phase 4: User Story 2 - run (P1)

- [ ] T009 [US2] Implement `equiv run` in tools/evidence/equiv_run.cpp:
  1. Refusals first, including a non-empty WORK, class I and `--runner-arg --bin-root`.
  2. Export.
  3. Worktrees.
  4. `python -I` runners with `--clock 2000-01-01T00:00:00+00:00`.
  5. Songs copy.
  6. Compare, with default exclusions scripts_r6_sha256 and driving_clean.
  7. Cleanup on every path.
  8. WORK/comparison.json and WORK/run.json.
  (FR-006..FR-008)
- [ ] T010 [US2] Write tests/evidence/equiv/refuses.cmake. It drives every refusal against a stand-in python that writes a marker file when started, and shows that no marker and no WORK file appear (8 of 8). It also runs `equiv run` on a planted git repository with a stand-in runner and two revisions (unchanged: identical; behaviour change: different). Register `evidence.r7_equiv_refuses_registered` (FR-014, SC-003).

## Phase 5: User Story 3 - export (P1)

- [ ] T011 [US3] Implement `equiv export` through `git rev-parse --verify`, `git ls-tree -r -z` and `git cat-file blob` in tools/evidence/equiv_export.cpp, with export-manifest.json sorted by path and the refusals (outside scripts/experiments, non-empty DIR, unknown revision, symlink or submodule) (FR-009)
- [ ] T012 [US3] Extend compare.cmake: export a planted repository revision twice (byte-identical files and manifest; CRLF blob kept byte for byte); a path outside scripts/experiments refused

## Phase 6: User Story 4 - report (P2)

- [ ] T013 [US4] Implement `equiv report` in tools/evidence/equiv_report.cpp (Markdown; estimate, interval, p, p_raw, hl, mde, outcome and holm_p values written `<withheld>`; stdout or atomic `--out`; `{markdown, sha256}` under `--json`) (FR-010)
- [ ] T014 [US4] Extend compare.cmake: the report of a different pair names the path, withholds the values, and is identical on repeat

## Phase 7: Polish

- [ ] T015 Run the tooling_portable and test_honesty governance checks; run both tests through the build token; tick the tasks

## Dependencies

T001-T003 come before all stories. US1 (T004-T008) comes before US2 (T009-T010), because run uses compare and
export. Within US2, T011 comes before T009's export step. US4 needs the comparison JSON of US1.

## Parallel examples

T002 and T004 can run beside T003. T013 can run beside T009 once T005 is done.

## Implementation strategy

MVP is US1 (compare with real-shaped fixtures). Then export, run and report.
