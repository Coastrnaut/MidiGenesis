# Tasks: Kit paired checks and blind listening packet (MG-1045)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Start condition**: pipelined. Implement only after MG-1044 is implemented on this branch. Tests are requested by
the spec; expected values come from the rev10 hand tables (sections 2-3) and are written before the code.

## Phase 1: Setup

- [X] T001 Add `tools/evidence/kit/verify/{check.cpp,compare.cpp,paired.cpp}` and `tools/evidence/kit/packet/packet.cpp` to `tools/evidence/CMakeLists.txt`; register `kit check`, `kit compare`, `kit paired`, `kit packet`
- [X] T002 [P] Register `evidence.r8_kit_ver_{check,roundtrip,compare,paired,faults,packet,boundary}` in `tests/evidence/CMakeLists.txt` running `tests/evidence/kit/verify.cmake -DMODE=<name>`, label `evidence`, TIMEOUT 600, pass on exit status only

## Phase 2: Foundational

- [X] T003 Implement the tuple extraction in `tools/evidence/kit/verify/check.cpp` (research R1: product `readSmf`, FIFO pairing per track/channel/key, velocity-0 off, `tick*480/division` with `ppq_not_integral`, unclosed notes ended at end of track with `unclosed_note`, channel dropped)
- [X] T004 [P] Planted MIDI builder in `tests/evidence/kit/verify.cmake` that writes SMF bytes from hex event lists (no product code makes goldens), with sha256 of each fixture in `expected.json`

## Phase 3: US1 product-side values (P1)

- [X] T005 [P] [US1] Fixtures `tests/evidence/kit/verify/g/{G01..G08,G11,G16,G17,G18,G19,G02G18,G20}/` (base, output, `locks.json` `mg.kit.locks/1`) and `verify/t/T1..T8`, with `expected.json` copied from the rev10 tables
- [X] T006 [US1] Implement lock set (locked tracks, onset in [start, end), whole track when no range), multiset merge, `P_num/P_den` (`p_defined` false for |L| = 0), `D_lock`, `R_scope` = failing scope checks, `E` = `D_lock` + (`N_scope` if `R_scope` > 0) with an output else `E_max` = `N_base` + `N_scope`, `acceptable` in `tools/evidence/kit/verify/check.cpp`
- [X] T007 [US1] Implement the round trip (writeSmf, readSmf, tuple compare) and `kit check` output `mg.kit.check/1`
- [X] T008 [US1] Test modes `check` (15 G rows, T1-T8) and `roundtrip` (3 tracks, 24 notes, 24/24)

## Phase 4: US2 compare (P1)

- [X] T009 [US2] Implement `kit compare` in `tools/evidence/kit/verify/compare.cpp` (mismatches by case and field, `missing_in_oracle`, `missing_in_product`, exit 5)
- [X] T010 [US2] Compare test: equal files pass; product `D_lock` 3 on G02 gives exactly one mismatch; a missing case reported

## Phase 5: US3 paired report (P1)

- [X] T011 [P] [US3] Fixture `verify/paired/` (plan with 20 units, check results with b = 6, c = 1, two B attempts failed)
- [X] T012 [US3] Implement `kit paired` in `tools/evidence/kit/verify/paired.cpp`: all planned units, no-output values for non-ok, outcome `acceptable` or `--outcome` boolean field, `mcnemarExact`, `signTest(diffs, "drop")` on E and D_lock with zeros counted, non-ok units listed
- [X] T013 [US3] Paired test: b 6, c 1, p 0.125, denominator 20, 2 non-ok listed, two runs byte-identical, zero-discordant case p = 1

## Phase 6: US4 fault checks (P2)

- [X] T014 [US4] Implement `tempo_changed`, `metre_changed`, `track_count_changed`, `program_changed` (locked track) and `out_of_scope_edit` in `tools/evidence/kit/verify/check.cpp`
- [X] T015 [US4] Faults test: one planted output per fault; lock values unchanged; scope start inside, end outside

## Phase 7: US5 listening packet (P1)

- [X] T016 [P] [US5] Fixture `verify/packet/pairs.json` (`mg.kit.pairs/1`, 6 pairs with track names and markers naming arms; one unmatched pair copy)
- [X] T017 [US5] Implement `kit packet` in `tools/evidence/kit/packet/packet.cpp`: label order by `mg.kit.order/1` (packet seed, pair index), copies named `pair-NN-X.mid`/`pair-NN-Y.mid`, strip meta 0x01-0x07, 0x7F and SysEx, `index.csv`, `answers.csv` with `X|Y|tie|neither|not evaluated` blank, key `mg.kit.packet_key/1` only at `--key`; optional operator renders (`render_a`, `render_b` in the pair file) copied as `pair-NN-X.<ext>` under the same labels, never generated; refusals `key_inside_packet`, `pair_unmatched`, `range` (1-200)
- [X] T018 [US5] Implement the leak scan (key strings of 4+ characters, case-sensitive and insensitive, every byte of every listener file; shorter strings listed `not_scannable`; `label_leak` exit 5)
- [X] T019 [US5] Packet test: 12 files, key outside, 0 leaks, 5 options per pair, in-folder key refused, unmatched pair refused, planted leak (an arm id left in a file name) caught

## Phase 8: Polish

- [X] T020 Boundary test `evidence.r8_kit_ver_boundary`: scan `tools/evidence/kit/verify/**` and `tools/evidence/kit/packet/**` for `tests/oracles` includes and link of `mg_oracle_*` targets; fail on any
- [X] T021 Compare the FR-002 formulas with `rev14-new-study-protocol-draft.md:77-114` and record any difference for research in plan.md
- [X] T022 Run the targeted tests through the test token: `^evidence\.r8_kit_`, `^governance\.`, `^docs\.`; record results here
  Results 2026-12-10 (slot-1, test token, Release Ninja, head after da5adfc94): r8_kit_ plus evolution.scoped_request 39/39 passed; docs 49/49 passed; governance 350 run: the 16 wrong_build stale-binary failures (r6_runner_*, r6_pipeline_reuse, r6_selfcheck_*, r6_reproduce_*, r6_release_*, r6_evidence_build_configurations) pass on a fresh full build (rerun 16/17), r6_model_ref_single_source fixed and passing, quality_gate and quality_gate_negative pass after the T11 fake-key fix (da5adfc94); remaining failures are the known integ ones not to fix: EBR-007 (r6_evidence_build_record), r8_dispositions, r8_spec_readers, r8_loc_census.

## Phase 9: Research positions a6 (2026-12-10)

- [X] T023 Spec, plan and tasks updated to research's a6 positions (PL-01..PL-05, `reimport_equal`): Clarifications Session 2026-12-10, FR-001/002/003/007, SC-004, SC-006, plan "Research positions a6"
- [X] T024 Add `ReadLimits::refuseDataAfterEot` (default false) to `include/midigenesis/midi/smf.h` and the `midi.data_after_eot` refusal in `src/midi/smf.cpp`
- [X] T025 In `tools/evidence/kit/verify/check.cpp`: R_scope 0 or N_scope plus `scope_checks_failed`; invalid output (import failure, `ppq_not_integral`, `track_id_ambiguous`) scored O empty and E_max; track id by name only with `track_id_ambiguous`; program in the tuple; `locked_program_changed` leaves the track out of O; strict scoring-path import; `round_trip_ok` = S-6 validity and `reimport_equal` = O4
- [X] T026 Update `tests/evidence/kit/verify.cmake` and `verify/faults/expected.json`: the program fault gives `locked_program_changed` with P 0/8, D_lock 8; the round trip checks `reimport_equal` and `round_trip_ok`
- [X] T027 Run `evidence.r8_kit_ver_*`, `oracle.lock_contract` (product leg: no listed divergence), the touched midi tests and `^(governance|docs)\.` through the test token; record results here
  Results 2026-12-10 (slot-3, round8/r8-positions-a6, Release Ninja, test token): oracle.lock_contract passed (21/21 S-6 groups, G22 1/1, 30/30 planted, 5/5 mutations; product 35/35 cases, 0 divergences); evidence.r8_kit_ 49/49 (ver 7/7, ctl 6/6: n1n3, n2n4, p1p2, expect OK, 67 fields 0 mismatches); ^(governance|docs|oracle)\. 471/472, the one failure governance.r6_evidence_build_record EBR-007 (known integ item: build inputs changed after the freeze by Round 8 integ commits, none of this branch's files); midi|smf|evidence.r8_kit_ area run 102/102.

## Dependencies

Setup and Foundational first. US1 before US2 (compare uses check output fixtures) and US3 (paired uses check
results); US4 extends US1's file; US5 is independent of US1-US4 (needs only MG-1043's order generator).

## Parallel examples

T004, T005, T011, T016 (fixtures) together; US5 alongside US1.

## Implementation strategy

MVP: US1 + US2 (product side and compare, the S-3 acceptance). Then US3, US5, US4.

## Phase 10: Convergence

- [X] T028 Add MG-1045-owned verify cases (hand hex listings pinned in verify/midi.sha256) for an output with bytes after End Of Track (`import_failed`, `midi.data_after_eot`, E = E_max), with `ppq_not_integral` and with an unnamed note track (`track_id_ambiguous`), each scored O empty and `round_trip_ok` false, per FR-002/SC-006 (partial; today covered only by MG-1102's product leg). Written, not yet compiled or run (2026-12-12): verify/invalid/ in evidence.r8_kit_ver_faults
