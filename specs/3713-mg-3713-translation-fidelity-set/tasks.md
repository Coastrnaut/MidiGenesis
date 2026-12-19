# Tasks: Translation fidelity test set (MG-3713)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md

## Phase 1: Setup

- [X] T001 Add tools/evidence/fidelity.cpp and tools/evidence/fidelity_commands.cpp to tools/evidence/CMakeLists.txt, and register fidelityCommands() in tools/evidence/commands.h and tools/evidence/commands.cpp
- [X] T002 Add mg_evidence_fidelity_test and tests evidence.fidelity_compare, evidence.fidelity_members and evidence.fidelity_run (LABELS evidence, TIMEOUT 300) in tests/evidence/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Implement in tools/evidence/fidelity.h and tools/evidence/fidelity.cpp:
  - the event model from mg::midi::readSmf (research R1);
  - PPQ rescale with an off-grid flag (R2);
  - parts keyed (channel, program at first note, drum flag) (R3);
  - note pairing that keeps same-pitch overlaps;
  - the category classifier, first-applicable order 1-16 (R4);
  - the lossless verdict, categories 1-12 plus 16 (R5);
  - the Wilson lower bound with z 1.959963984540054 and 6 decimals (R6).

## Phase 3: User Story 3, trust the comparator (P1)

- [X] T004 [US3] Write planted synthetic SMF cases in tests/evidence/fidelity/test_fidelity.cpp: one per category 3-16, plus parse failure (1) via a corrupt file. Each case expects its category first.
- [X] T005 [US3] Add 7 normalisation cases to tests/evidence/fidelity/test_fidelity.cpp, each expected lossless: running status, note-off as velocity 0, in-tick order, format 0 vs 1 and chunk order, end-of-track position, delta encoding, exact PPQ change. Add one off-grid PPQ case that is expected as a loss.
- [X] T006 [US3] Implement `fidelity-compare --source --target [--json]` in tools/evidence/fidelity_commands.cpp

## Phase 4: User Story 1, set A chart-first (P1)

- [X] T007 [US1] Implement `fidelity-members` for set A in tools/evidence/fidelity_commands.cpp:
  - pin the definition sha256 ef73b4f7…a5e288;
  - require exactly 400 manifest rows `# id\tmgchart_path\tdialect`;
  - write members.tsv and members.json;
  - refuse outputs inside a Git working tree.
- [X] T008 [US1] Implement `fidelity-run` in tools/evidence/fidelity_commands.cpp:
  - write run.json first (binary sha256, version, definition and members sha256), checking `--members-sha256`;
  - stages export (`midigenesis midi-export` via mg::platform::runCommand; non-zero exit is category 2 with the first stderr line), import (`--import-command`, else category 2 `no_midi_to_mgchart_importer`), export 2, compare;
  - rows.tsv per data-model;
  - `--jobs N` yields byte-identical output.
- [X] T009 [US1] Implement `fidelity-report` in tools/evidence/fidelity_commands.cpp: shares, Wilson bounds, A verdict at 95% end to end, per-category and per-level counts, hashes, and no paths.
- [X] T016 [US1] Add the set A chart comparison step (chart 1 vs chart 2, sorted notes per track, run when chart 2 exists) to tools/evidence/fidelity.cpp and fidelity_commands.cpp (analysis C1)
- [X] T010 [US1] Add a run test to tests/evidence/fidelity/test_fidelity.cpp. Run a fake product command (mg_evidence_fidelity_test acting as the export and import stub) over planted members, and expect byte-identical reruns at `--jobs 1` and 3 and a report with no path separator and no 32-hex string (analysis C2).

## Phase 5: User Story 2, set B MIDI-first (P2)

- [X] T011 [US2] Add the set B draw to `fidelity-members` in tools/evidence/fidelity_commands.cpp:
  - read corpus.tsv header names path, fold, source and genre;
  - use fold 0 only, 200 per source (lakh, giga), ordered by sha256("fidelity-v1:"+sha) ascending;
  - refuse when a source has fewer than 200.
- [X] T012 [US2] Add set B to `fidelity-run` and `fidelity-report` (MIDI 0 → chart → MIDI 1; the B verdict at 90% conditional; descriptive breakdowns by source and genre) in tools/evidence/fidelity_commands.cpp
- [X] T013 [US2] Add a members test with a synthetic corpus in tests/evidence/fidelity/test_fidelity.cpp (draw order, the shortfall refusal).

## Phase 6: Polish

- [x] T014 Run the targeted tests (`ctest -R "^evidence\."`) and `ctest --preset agent-ninja-product`.
- [X] T015 Run of record. It is deferred: only on a gated drop containing MG-3712 and MG-3714. Record the binary sha256 first, and commit aggregates and hashes only. Done 2026-12-18 on gated drop build-proto-f720663c14, midigenesis.exe a2c77942…fbad: set A 196/400 (first record), set B void per research ruling; evidence/record-f720663c14.json.

## Dependencies

T001-T003 come before every story. US3 (T004-T006) comes before US1 and US2. US1 comes before US2 (shared run/report). T015 waits on MG-3714.

## Parallel opportunities

T004 and T005 (same file, separate cases) can be written together with T006. T011 and T013 can run beside T009.

## MVP

US3 plus US1 without a run of record: a trusted comparator and a set A pipeline that is complete except for the importer.
