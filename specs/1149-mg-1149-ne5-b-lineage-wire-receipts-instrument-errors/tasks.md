# Tasks: NE5' b, lineage, wire receipts, instrument-error classes, frozen version (MG-1149)

**Input**: Design documents from `specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: requested (Constitution V test-first; spec FR-007 names the CTest `ne5.lineage_receipts`). Expected values
and fixtures are written by hand before the code, and the CTest must fail without the implementation.

**Paths**: `NE5` = `tests/oracles/ne5` (the MG-1148 endpoint folder); `Q` = `tests/oracles/ne5/q10`. Endpoint working
name `mg_oracle_ne5` (MG-1148 owns the final name, main dispatcher, identity hash and multiset).

**Start condition**: implement starts only after MG-1148 is reported done and MG-1134's record field list is fixed
(plan.md "Dependencies and sequencing"). Never touch the frozen bin-root, the freeze worktree, reserve-build binaries,
MidiGenesis-out or out/r6-holdout; no network, no provider, no paid command.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Read MG-1148's merged plan and sources; record the final endpoint target name, main dispatcher entry and identity-hash function in plan.md "Structure Decision" (replace the working name `mg_oracle_ne5` everywhere in this folder's docs if it differs) in specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors/plan.md
- [X] T002 [P] Add byte copies of q10-rule-v2.md and q10-cases-v2.md from `origin/research/paper` (commit 430ab711d) and write Q/inputs/SOURCE.md naming path, commit and sha256 (`01ad3410ab8058f9ff618e9e42df12848422c3bb3e2080fc192f0a021609cdf3`, `fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263`) in tests/oracles/ne5/q10/inputs/
- [X] T003 Compare MG-1134's fixed record field list with contracts/q10-input-records.md; fill its "MG-1134 field map" section (rename map only); if MG-1134 lacks a field NE5' needs, raise it to the lead as an MG-1134 sidecar acceptance gap and stop implement until resolved, in specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors/contracts/q10-input-records.md

## Phase 2: Foundational (blocking prerequisites)

- [X] T004 Write Q/expected.tsv by hand from q10-cases-v2.md per contracts/q10-expectation-file.md: header `# source q10-cases-v2.md sha256 fdf8cb3a…107263` (full hash), 45 `song` rows, 5 `set` rows, 4 `sens` rows; flags in the data-model.md vocabulary; totals none 9, model 19, instrument 15, ambiguous 2, in tests/oracles/ne5/q10/expected.tsv
- [X] T005 [P] Write Q/planted/expected-x02-swap.tsv: a copy of expected.tsv with only the causes of Q10-R7-6d (`model`) and Q10-R7-3a (`instrument`) swapped, in tests/oracles/ne5/q10/planted/expected-x02-swap.tsv
- [X] T006 Implement the case-directory reader per contracts/q10-input-records.md (song.json, run.json, answers.jsonl + answers/<w>.txt, wire.jsonl, receipts.jsonl, snapshot.jsonl, supersede.jsonl, sidecar.jsonl, windows.json); an absent required file or unparseable line is a `missing_record`/`unparseable_record` failure, never a refusal; reuse tests/oracles/metric_family/json.cpp and fileformat/sha256.cpp only, in tests/oracles/ne5/q10_records.cpp and q10_records.h
- [X] T007 Implement path and output guards: refuse any input or output path with a component `MidiGenesis-out` or `r6-holdout` (`ne5.path.forbidden`), refuse an existing output folder (`ne5.out.exists`), refuse unreadable named inputs (`ne5.input.unreadable`), and enforce bounds "64 windows, 100 000 notes, transform depth 32" (`ne5.bounds`), in tests/oracles/ne5/q10_records.cpp
- [X] T008 Add the MG-1149 sources to the MG-1148 endpoint's `mg_add_oracle_target` source list (no product link, no product include) and register the CTest `ne5.lineage_receipts` (CMake `-P` driver, timeout 900, label `oracle`) in tests/oracles/CMakeLists.txt
- [X] T009 Write the CTest driver skeleton: verify Q/inputs copies against SOURCE.md sha256, verify Q/manifest.sha256, re-derive every `song.mid` from `hex/song.hex` with the endpoint's `--hex2mid`, then run the stages added by later tasks; fail on the first mismatch with the case id, in tests/oracles/ne5/Q10LineageReceipts.cmake

**Checkpoint**: expectation files written by hand, reader and guards in place, CTest registered and failing (no classifier yet).

## Phase 3: User Story 1 - Origins from raw records; the sidecar is checked, never trusted (P1) MVP

**Goal**: every exported note gets an origin or `unattributed` from the rebuild; the sidecar is compared with it.
**Independent Test**: on fixtures B01, B06, B07, B08, R7-1a, R7-2a, R7-2b, R7-3a..3d, R7-4a..4e, R7-5b, R7-5c, R7-7a, R7-7b the per-note origins and Q10 equal expected.tsv.

### Fixtures for User Story 1 (write first)

- [X] T010 [P] [US1] Hand-build case directories (records + hex/song.hex) for Q10-B01..B12 per their construction rows, in tests/oracles/ne5/q10/cases/Q10-B01..Q10-B12/
- [X] T011 [P] [US1] Hand-build case directories for Q10-R7-1a..1c, R7-2a, R7-2b, R7-3a..3d, R7-4a..4e, R7-5a..5c, R7-7a, R7-7b (R7-5c with arm `P+`), in tests/oracles/ne5/q10/cases/
- [X] T012 [US1] Generate song.mid for the T010/T011 cases with `--hex2mid` and add every fixture file's sha256 to tests/oracles/ne5/q10/manifest.sha256

### Implementation for User Story 1

- [X] T013 [US1] Implement NE5''s own answer reader for the note subset of contracts/q10-input-records.md (`note`, `repeat`, `loop`, `pattern`, `tool_ref`, `tool_copy`, `merge`, `tickconv`, `clamp_end`); any other construct yields `unattributed` reason `undeclared_construct`, in tests/oracles/ne5/q10_answer_reader.cpp and .h
- [X] T014 [US1] Implement the rebuild: expand only whitelisted transforms (repeat, loop, pattern, merge, declared tick conversion, declared clamp at E), take a tool result only when the accepted answer selects it and reject results from another song, the other arm, a stale revision, a rejected draft, not delivered or delivered after the answer; apply export rules (tick rounding, clamp at E, role → track and channel), in tests/oracles/ne5/q10_rebuild.cpp and .h
- [X] T015 [US1] Implement origin assignment and multiset matching against the MG-1148 SMF multiset: stable source order (window, answer offset, chain), SMF copies beyond the rebuild count → `unattributed` `multiplicity_exhausted`, rebuild copies missing from the SMF → `multiset_differs`; P+ songs only `model_direct`/`deterministic_expansion`; never read sidecar origins; count unattributed notes per reason, in tests/oracles/ne5/q10_rebuild.cpp
- [X] T016 [US1] Implement the sidecar check per data-model.md (cause_ref, transform_chain, multiplicity_index, `current` state, binary_identity, run_label, cycles, missing parent, missing/truncated record), only for windows whose records and rebuild passed, in tests/oracles/ne5/q10_sidecar.cpp and .h
- [X] T017 [US1] Add the `q10` subcommand (contracts/ne5-q10-cli.md) writing `song-report.json` per contracts/q10-reports.md with sorted keys and the console line `ne5 q10 <song_id> written <path>` only, in tests/oracles/ne5/q10_set.cpp and the MG-1148 main dispatcher

**Checkpoint**: on the US1 fixture rows the per-note origins, unattributed reasons and Q10 values match expected.tsv;
cause classes and flags are checked from US3 (T022, T025) on.

## Phase 4: User Story 2 - Wire receipts tie every accepted answer to the request record (P1)

**Goal**: record and wire consistency, run label and binary identity checks.
**Independent Test**: B13, R7-3e, R7-6a..6h, X03, X05, X06 give their expected record failure and class.

- [X] T018 [P] [US2] Hand-build case directories for Q10-B13, R7-3e, R7-6a..6h, X03, X04, X05, X06 and add them to manifest.sha256, in tests/oracles/ne5/q10/cases/
- [X] T019 [US2] Implement the record check: one accepted answer per window, sha256(bytes) = `response_sha256` = wire `response_sha256`, wire record present, parseable, not duplicated; `run_label` and `binary_identity` true; a mock answer in a `real` run is `false_label`; record whether the wire record proves an intact answer (success + sha256), in tests/oracles/ne5/q10_classify.cpp and .h
- [X] T020 [US2] For each window with a record failure (every window when the run label or binary identity is false) skip its rebuild and sidecar check and set aside the SMF notes whose on tick lies in that window's declared range [start, end) from the multiset comparison and origin check; other windows are still rebuilt and checked (X04), in tests/oracles/ne5/q10_rebuild.cpp

## Phase 5: User Story 3 - One cause class per failure, reported per arm (P1)

**Goal**: classification, flags, per-arm set report, pilot no-go, sensitivity.
**Independent Test**: `check` prints `ne5 check PASS 54/54` on expected.tsv and 2 mismatches + exit 5 on the swap file.

- [X] T021 [P] [US3] Write the set files Q10-P01..P05 (16 cells each, composed of fixture ids per the case file's construction) and Q10-S01..S04 (main cells), in tests/oracles/ne5/q10/sets/
- [X] T022 [US3] Implement classification: model if any rebuild failure; else instrument if any instrument record failure (missing wire, wire proves intact answer, false label or identity) or any sidecar failure; else ambiguous if any record failure; else none; every other failure becomes a flag (`instrument_flag`, `ambiguous_flag`); product and route flags per failure kind using the data-model.md vocabulary, in tests/oracles/ne5/q10_classify.cpp
- [X] T023 [US3] Implement the `set` subcommand: per-arm initiated, class, flag and unattributed counts; `pilot_verdict` "no-go iff a pilot cell has cause instrument", `n/a` without pilot cells; sensitivity `excluded` iff Q10 is the only failing check and cause ∈ {instrument, ambiguous}, else `stays_failure`, `not_failed` when Q10 = 1; console prints only `ne5 set <set_id> written <path>`, in tests/oracles/ne5/q10_set.cpp
- [X] T024 [US3] Implement the `check` subcommand: refuse `ne5.expect.source_mismatch` when the header sha256 differs from the case file's; compare every row; print `ne5 check PASS n/n` or `FAIL <k> mismatches` with one line per mismatching id, in tests/oracles/ne5/q10_set.cpp
- [X] T025 [US3] Extend the CTest driver: run all 45 cases and 9 sets into the test build folder, `check` against expected.tsv (must PASS 54/54), `check` against the swap file (must exit 5 with exactly 2 mismatches: R7-6d, R7-3a), and a planted header-hash change (must refuse `ne5.expect.source_mismatch`, exit 7), in tests/oracles/ne5/Q10LineageReceipts.cmake

## Phase 6: User Story 4 - Frozen version and changed-binary refusal (P2)

**Goal**: write-once frozen record; refusal before any song is read.
**Independent Test**: same binary passes; one byte appended to the binary, rule copy or case copy is refused by name (3 of 3).

- [X] T026 [US4] Implement `freeze` (create-new; `ne5.freeze.exists` when present) writing the record of contracts/q10-reports.md with the MG-1148 identity hash and both file sha256 values, in tests/oracles/ne5/q10_version.cpp and .h
- [X] T027 [US4] Implement the version check run first by `q10` and `set`: `ne5.version.no_record`, `ne5.version.changed_binary`, `ne5.version.changed_rule`, `ne5.version.changed_cases`; every report carries `endpoint_hash` and `frozen_record_sha256`, in tests/oracles/ne5/q10_version.cpp
- [X] T028 [US4] Extend the CTest driver: freeze once into the test folder, a second freeze refused; copy the endpoint and append one byte (on macOS re-sign the copy ad hoc with `codesign -s - -f`, failing loudly if unavailable), run it → `ne5.version.changed_binary`; one-byte-changed rule and case copies → `changed_rule`, `changed_cases`; a `MidiGenesis-out` path → `ne5.path.forbidden`; an existing output folder → `ne5.out.exists`, in tests/oracles/ne5/Q10LineageReceipts.cmake

## Phase 7: Polish and cross-cutting

- [X] T029 [P] Add a determinism step: run two cases twice into separate folders and require byte-equal reports, in tests/oracles/ne5/Q10LineageReceipts.cmake
- [X] T030 [P] Write tests/oracles/ne5/q10/README.md: what each folder holds, how to add a case (hex → `--hex2mid` → manifest → expected row by hand), the operating rules (no quiet-window runs, no study cells before their last end record, forbidden folders) and that the RT reviewer recomputes expected values before any F0 row 10 PASS
- [X] T031 Run targeted tests (cycle-time rule 2) through the test token: `ctest -R "^(ne5\.|governance\.oracle_independence$|oracle\.smf_contract$)"` and `^(governance|docs)\.`; MG-1148's `ne5.independent_multiset` must pass unchanged (SC-005); record logs for the gate
- [X] T032 Run the quickstart.md steps and tick this file's tasks; confirm `grep -c "\- \[ \]" checklists/*.md` is 0, in specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors/tasks.md

## Dependencies and execution order

- Phase 1 → Phase 2 → US1 → US2 → US3 → US4 → Polish. T003 gates implement (MG-1134 fields). US2 reuses the US1 reader
  and rebuild; US3 needs every case (US1 + US2 fixtures); US4 needs `q10`/`set` (T017, T023) but not the classifier.
- Within each story fixtures come before code; the CTest fails until the story's code lands.

## Parallel opportunities

- T002 with T001; T005 with T004 after T004's header is fixed; T010, T011 and T018 (disjoint case folders); T021 with
  T022; T029 with T030.

## Implementation strategy

MVP = Phases 1-3 (US1: origins and sidecar check on the US1 fixtures). Then US2 (records), US3 (classes, sets, X02 —
the feature's acceptance `ne5.lineage_receipts` 54/54), US4 (freeze). One group branch, a commit after each task group.


**Finish notes (2026-12-11):** targeted run after `git merge origin/main` (log build/s2_targeted.log in slot-1, 1587 tests, regex `^(core|cli|listen|studio|evidence|oracle|ne5|ne6|governance|docs|mcp)\.`): every test of this feature passed. The 8 failures were load timeouts (r6_ledger_cpp_record_diff, r6_repo_check_helpers, r7_tests_no_holdout_names; all pass on rerun), a stale README status count from round8/specs (fixed in 788ba6f8b), missing pin classes and test-honesty reasons for the S2 fixtures (fixed), the MG-1140 listen error rows not read by core.r6_exit_table_unified (one-line parse fix), and governance.r6_evidence_build_record (build inputs changed after the freeze by commits outside this group; not caused by S2).

## Phase 8: Convergence

- [x] T033 (2026-12-30; independent reader: may be ticked with his corrections 1 to 5, C:/GIT/MidiGenesis-tmp/closeout/reads-g22-c.md, second part, sha256 e1ab6dd818, read at 7d63e7d777; they are in, and the sentence of point 2 went out again on the word of a second reader, because MG-5365 closed the three gaps: closeout/reads-5365.md, fourth look, sha256 686d338966, read at 76e31fd26b; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt: contracts/q10-input-records.md, "T033"; the sentence below on missing records is out of date) Compare contracts/q10-input-records.md with MG-1134's record list, now fixed in specs/1134-mg-1134-fullsong-records-resume (settings line, `generation`, `final`, kept song). It has no lineage sidecar, no tool-result receipts and no wire `result` fields, so the "MG-1134 field map" section is still empty. Record the result there and raise the missing fields to the lead as an MG-1134 acceptance gap per T003 and the spec Assumptions (partial)
- [X] T034 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: ne5.lineage_receipts no. 6478 Passed, its step 5) Test the `ne5.bounds` refusals (65 windows, more than 100 000 notes, transform depth 33) in tests/oracles/ne5/Q10LineageReceipts.cmake and require exit 7 with no report. Also refuse a sidecar parent chain deeper than 32, which tests/oracles/ne5/q10_sidecar.cpp:52 now stops following without any failure, per FR-011 (partial)

Note 2026-12-30: T034 is written (step 5 of tests/oracles/ne5/Q10LineageReceipts.cmake and the refusal in q10_sidecar.cpp); not built. The
box waits for the log of the gate.
