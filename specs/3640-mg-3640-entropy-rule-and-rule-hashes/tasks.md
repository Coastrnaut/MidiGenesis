# Tasks: MG-3640 lead interval entropy rule (E1) and rule hashes

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/verdict.md, quickstart.md
**Tests**: requested by the spec (SC-1..SC-4).

## Phase 1: Setup

- [X] T001 Copy the bin folder (C:/GIT/MidiGenesis-tmp/funk-bin-d154, with mg_evidence review-serve) to a private scratch folder and run the unchanged scripts/experiments/review/tests/accept_test.py against it as the baseline

## Phase 2: Foundational (E1 measure)

- [X] T002 Add E1_RULE (id "E1", definition "lead-interval-entropy/1", max_drop 0.2, log_base 2, report_only False), lead_intervals(raw, lead_track) (top note per onset, absolute semitones, rests ignored) and interval_entropy(intervals) (bits, None under one interval) to scripts/experiments/review/review_evidence.py
- [X] T003 Add entropy_check(child_raw, original_raw, lead_track, rule=None, new_step=True) to scripts/experiments/review/review_evidence.py returning rule, lead, final/o {entropy, intervals, onsets}, delta (rounded to 12 decimals), outcome pass|fail|unmeasured, codes e1_entropy_drop|e1_unmeasured, blocking_mode and blocking

## Phase 3: User Story 1 - a new step with a lead entropy drop is refused (P1)

**Independent test**: a synthetic O/final pair whose lead loses interval variety by more than 0.2 bits fails; one losing 0.2 or less passes.

- [X] T004 [US1] Add E1_SINCE = "2026-12-17T17:00:00Z" and registration(contract, files, grandfathered) to scripts/experiments/review/accept.py implementing FR-3 order (built-in/list file -> step.json beside the final MIDI matched by midi_sha256 and step id -> new), reporting step, status, source, utc, since and note
- [X] T005 [US1] Wire E1 into accept() in scripts/experiments/review/accept.py: out["e1"] with registration, a blocking failure appends the "e1_entropy_drop (E1): ..." cause to the retained-reference causes
- [X] T006 [US1] Add --grandfathered FILE (one id per line, # and blank lines ignored, unreadable -> error verdict) and --e1-report-only to main() in scripts/experiments/review/accept.py
- [X] T007 [P] [US1] Write scripts/experiments/review/tests/entropy_rule_test.py: E1 math on known sequences (chords, rests, unison, <2 onsets), fail and pass fixtures (drop > 0.2 fails, exactly 0.2 passes)

## Phase 4: User Story 2 - grandfathered steps are reported only (P1)

**Independent test**: the failing fixture keeps a verdict free of E1 causes when grandfathered by each source.

- [X] T008 [US2] Extend scripts/experiments/review/tests/entropy_rule_test.py with registration cases: built-in id, list file, step.json before/at/after E1_SINCE, mismatched hash, bad utc, no record (new)

## Phase 5: User Story 3 - stamp and rule hashes for replay (P1)

**Independent test**: stamp text per mode; rule hashes equal independently computed review-serve hashes.

- [X] T009 [US3] In scripts/experiments/review/accept.py build the stamp from 128-142+RG7 [+HD1 as before] [+E1 when e1 blocking_mode]
- [X] T010 [US3] Add RULES table and rule_hashes(enabled) to scripts/experiments/review/accept.py: files {accept.py, review_evidence.py} via ev.file_hash and per rule {id, functions, enabled, blocking_mode, code_sha256 = ev.bytes_hash of the functions' source joined by one newline}, ordered by id; present on error verdicts too
- [X] T011 [US3] Update scripts/experiments/review/tests/accept_test.py: stamp 128-142+RG7+HD1+E1 for the unregistered fixture, +E1 dropped by --e1-report-only and for a grandfathered id, e1 block present, rule_hashes equal independent hashes, error verdict carries rule_hashes, unreadable --grandfathered is an error, and run tests/entropy_rule_test.py as a subprocess (analyze I1: CTest coverage without a CMake change)
- [X] T012 [US3] Update the module docstring of scripts/experiments/review/accept.py (E1, grandfathering, stamp, rule hashes)

## Phase 6: User Story 4 - re-check without a record (P2)

- [X] T013 [US4] Cover in scripts/experiments/review/tests/entropy_rule_test.py: no id and no step.json -> new and blocking (default_new)

## Phase 6b: User Story 4 - hook survival and label (P2, decisions 161 and 163)

- [X] T017 [US4] Add lead_top_line(raw, track) and hook_survival(map, child_raw, o_midi_sha256) to scripts/experiments/review/review_evidence.py per FR-8/FR-9 (Music's hooksurv.py method; survival 0..1; label "lead/hook replaced" at 0; null with reason for another O, unmapped or no occurrence)
- [X] T018 [US4] Add --hookmap FILE to scripts/experiments/review/accept.py: out["hook_survival"] report (never a cause or stamp part), map sha256, hook_161 in rule_table and rule_modes (enabled with a map, blocking_mode False)
- [X] T019 [US4] Tests: survival 1 / partial / 0 with label / another O / unmapped in scripts/experiments/review/tests/entropy_rule_test.py; end to end in scripts/experiments/review/tests/accept_test.py (tie keeps the hook: 1; clav collapsed: 0 and the label; verdict and causes unchanged by --hookmap; unreadable map -> error)
- [X] T020 [US4] Report the 8 strict steps' hook survival with Music's maps beside E1 in C:/GIT/MidiGenesis-tmp/f19/e1/

## Phase 7: Polish and measurement

- [X] T014 Run entropy_rule_test.py and accept_test.py with the copied bin folder; both OK
- [X] T015 Report-only measurement: run the 8 strict contracts of C:/GIT/MidiGenesis-tmp/f19/d154/run.sh with the branch accept.py, write verdicts and an E1 summary (final, O, delta, registration, verdict unchanged vs d154) to C:/GIT/MidiGenesis-tmp/f19/e1/
- [X] T016 Commit and push feat/mg-3640-e1-rule-hashes (no merge)

## Dependencies

T001 -> T002 -> T003 -> T004..T006 -> T009 -> T010 -> T011; T007/T008/T013 after T003/T004; T014 after all code; T015 after T014.
Parallel: T007 beside T004-T006 (different file).

## Strategy

MVP = US1 (E1 blocking for new steps); US2 and US3 complete the owner's scope; all ship in one branch.

## Phase 8: Amendment (decision 160 as corrected by the lead, 2026-12-17)

- [X] T021 Take E1 from the scorer's CHART term melody.interval_entropy (suggest output) in scripts/experiments/review/accept.py, with the decision in scripts/experiments/review/review_evidence.py entropy_check(final_norm, o_norm); report norm and bits, limit 0.2 on the normalised delta; no Python reimplementation
- [X] T022 Update scripts/experiments/review/tests/entropy_rule_test.py and accept_test.py for the scorer-term E1 (fail, pass, limit, unknown term); both OK
- [X] T023 Re-measure the 8 strict steps in C:/GIT/MidiGenesis-tmp/f19/e1/ and compare each delta with Music's ledger/ent160.py to 1e-9

## Phase 9: Decisions 168 and 171 (lead, 2026-12-17)

- [X] T024 [US1] e1_short_lead (decision 168): moving intervals from the scorer's analyze explanation (fallback: computed from the documented extraction), flag under 24 on either side, report only, in scripts/experiments/review/accept.py
- [X] T025 Audit accept.py for add/remove refusals; remove the attack-count refusal, align source lines with difflib against the spans, keep every guard (FR-11) in scripts/experiments/review/accept.py
- [X] T026 Lane counts report (FR-12) in scripts/experiments/review/accept.py
- [X] T027 Tests: added-notes and removed-notes candidates fail only on guards, source alignment, lane counts, the short-lead flag (scripts/experiments/review/tests/entropy_rule_test.py, accept_test.py)
- [X] T028 Rerun the 8 strict steps; identical apart from the new columns and flags; push
- [X] T029 RG7 exempts lane 27 (FR-13) in scripts/experiments/review/review_evidence.py; test in scripts/experiments/review/tests/entropy_rule_test.py (27 far out passes, 10 fails)
