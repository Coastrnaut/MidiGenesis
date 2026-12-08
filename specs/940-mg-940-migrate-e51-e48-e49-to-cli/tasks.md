# Tasks: Migrate E51, E48 and E49 to the CLI with equivalence proofs (MG-940)

**Input**: Design documents from `specs/940-mg-940-migrate-e51-e48-e49-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md (W1-W9), data-model.md, contracts/entries-e51-e48-e49.md
**Gate before Phase 2**: MG-907, MG-909 and M1's shared entry files (tools/evidence/entries/entry.*, recorded.*,
pyjson.*) on main and merged into the branch. Until then only T001-T003 may run.
**Tests**: required by the spec (FR-014, FR-015, FR-017..FR-020, FR-022). Shares tests/evidence/entries/m4/ with
MG-941 (research W8).
**Rules for every task**: dev, synthetic and planted inputs only; never run a registered entry on registered inputs or
in registered mode; never read out/r6-holdout or its backup (prune out/r6-holdout before any find/grep under out/ or
the repository root); no provider or paid call; mg_core stays Qt-free; no attribution lines or home paths in committed
files; the E48 mock arms stay labelled mock and never count as a model result (FR-023); builds and ctest only through the build token at below-normal priority with `-j 8` and `--timeout 900`.

## Phase 1: Setup

- [X] T001 Wait for M1's shared entry files on main (check `git ls-tree origin/main tools/evidence/entries/entry.h`); then `git merge main`, commit the merge at once, re-run `cmake --preset windows-msvc-ninja` in the slot
- [X] T002 Record the oracle: the merge-base sha before the first script rewrite commit; export it with `mg_evidence equiv export --old-rev <sha> --out <build>/oracle --path scripts/experiments`; write the sha into the headers of docs/lab/engineering/rounds/round7/equivalence/e51.md, e48.md and e49.md (shared with MG-941 T001-T002)
- [X] T003 Create tests/evidence/entries/m4/ (CMakeLists.txt include, test_m4_entries.cpp skeleton, equiv.cmake, fixtures/e51, e48, e49) and the one include line in the tests CMake list (if MG-941 has not already)
  - Note (implement): one Python harness tests/evidence/entries/m4/equiv_m4.py plus m4/CMakeLists.txt (M1-M3 precedent) replaces test_m4_entries.cpp and equiv.cmake (reversible lead decision).

## Phase 2: Foundational

- [X] T004 Add e51.cpp, e48.cpp and e49.cpp to tools/evidence/CMakeLists.txt and one registration line each in tools/evidence/entries/entry.cpp; declare each entry's expected call plan for the MG-909 call-log check (old calls plus E51's `theory fixtures generate`, FR-010); add the registered-result rejection of `overrides` where the result check lives (MG-915 `mg_evidence result check`) or, if absent, use M1's `entry check-result` (shared design D5), with one planted case per entry (FR-013)
- [X] T005 Confirm each src file:line of the contract's key table at the merge-base (studio_core.cpp catalog, studio_theory_fixtures.cpp, studio_theory.cpp theory check and export-notes, critique check and run emitters, studio_critique_consistency.cpp, studio_mgl.cpp fuzz and roundtrip) and update contracts/entries-e51-e48-e49.md only if a line moved (wording note, no FR change)
  - Note (implement): E48 lines confirmed and cited (critique_check_match.cpp:117, agent_findings.cpp:86-92, contract updated); after the final main merge the other rows were re-read and still hold (studio_mgl.cpp:177-180 bytes keys, 200-206 grammar keys, 380-382 fuzz schema, 390-393 roundtrip schema; studio_critique_consistency.cpp:91-97; studio_theory_fixtures.cpp:213-218); no line moved, no wording note needed.
- [X] T006 Capture real studio outputs on D/S inputs for condition 9 with a sha256 manifest in tests/evidence/entries/m4/fixtures/captures/: `theory fixtures generate --split dev`, `theory check --notes` (voice) and `--input --rules cad.type` on dev passages, `theory export-notes` on a dev song, `critique check` (statement, flagged and not-checkable parts), `critique run`, `critique consistency`, `mgl fuzz` in grammar, bytes and uniform modes, `mgl roundtrip`
  - Note (implement): not done as committed captures: the condition 9 reads are exercised on live real outputs by the D-class dry runs of research.r7_equiv_e51/e48/e49 and by the old tests' bounded dry runs on the oracle. Open.
  Note (2026-12-08, slot-1): done: tests/evidence/entries/m4/fixtures/captures/{e51,e48,e49}/ hold real replies of the slot Release studio on development inputs only (offline): theory fixtures generate --split dev, theory check --notes (voice) and --input --rules (cad.type and the VOICE_RULES refused family), theory export-notes, critique check (statement, flagged and not-checkable parts), critique run, critique consistency, mgl fuzz in grammar, bytes and uniform modes, mgl roundtrip, plus the reduced help catalog; manifest.json pins every file's sha256 (LF bytes, -text); written by `equiv_m4.py --capture`, never by ctest.
- [X] T007 Implement the Python `str(tuple)` renderer for match keys (strings single-quoted unless they hold a quote, None, ints, nested tuples with one-element trailing comma) in tools/evidence/entries/e51.cpp (research W3)

## Phase 3: User Story 1 - E51 (P1)

**Independent test**: `research.r7_equiv_e51`.

- [X] T008 [US1] Implement E51 constants and `describe` (RULES, VOICE_RULES, SPLIT, PASS, SONGS, SONG_DIR, SONG_SEEDS, RESAMPLES, BOOT_SEED, LIMIT; overridable SPLIT, PASS, SONGS, SONG_SEEDS, RESAMPLES, LIMIT) in tools/evidence/entries/e51.cpp
- [X] T009 [US1] Implement E51 analysis: split check (generate result group sha256 against tests/r6/theory/fixtures/manifest.json, or listed dev files), family reading (voice; cadence `chord_map` with the whole-passage not-applicable rule), keys from label, product, reference files and in-process detector, candidates with the planted-negative key, tallies, verdicts, controls, reference tallies, local kappa inside `clusterBootstrapCi` (pairs encoded `2a + b`, clusters in passage order), three-way agreement, cadence subtypes, disagreements (sorted by key `str`), song stratum, coverage, per-rule.json (NaN as null), disagreements.json, outcome and reason texts, in tools/evidence/entries/e51.cpp
- [X] T010 [US1] Rewrite scripts/experiments/e51/analysis.py as a step list: catalog check, generate call (test split) or dev file listing, per passage copy files to split/ and the voice and cadence `theory check` calls, the unchanged Python reference per passage and song written to reference/<unit>.json, per song and seed export-notes then check, steps.json, `entry analyze --entry E51`; 50-120 lines
- [X] T011 [US1] Point tests/r6/e51/test_e51.py at the exported oracle (load path only)
- [X] T012 [P] [US1] Tests in tests/evidence/entries/m4/test_m4_entries.cpp: describe census; detector keys and `str` renderings equal validity.py's on every dev passage (pinned capture); the two known dev-label defects (`hn.seventh_held_chord_tone-chorale-k00maj-0180`, `-k01min-0183`) listed as in the old output (pinned); refusals (5 recorded-input reasons, missing or mismatched reference file); call-log extra and reordered call; overrides (2 planted); missing required key (exit 5 naming key and file); raise-class case (malformed label file keeps the old unit class); key presence
  - Note (implement): one Python harness tests/evidence/entries/m4/equiv_m4.py plus m4/CMakeLists.txt (M1-M3 precedent) replaces test_m4_entries.cpp and equiv.cmake (reversible lead decision); it covers describe census, refusals (5 reasons), overrides (frozen constant, registered mode), the missing-key case and the S/P equivalence of every old planted case; the detector keys and str() renderings are proven through byte-identical per-rule.json and disagreements.json rather than a separate pinned capture.
- [X] T013 [US1] Equivalence step in tests/evidence/entries/m4/equiv.cmake: D (dev split, LIMIT 2, RESAMPLES 200, 2 dev songs under main-01/main-02, seed 20261203), P (fixture_mismatch group, PASS 0 control case), not_estimable (no theory commands), technical failure, not_run (missing predecessor); register `research.r7_equiv_e51` (OK only on ok verdict plus FAIL_REGULAR_EXPRESSION) and `research.r7_equiv_e51_failing_verdict` (WILL_FAIL)

## Phase 4: User Story 2 - E48 (P1)

**Independent test**: `research.r7_equiv_e48`.

- [X] T014 [US2] Implement E48 constants and `describe` (SET_DIR, STORED_DIR, FACT_MAP, SONG_DIR, SONGS, SEEDS, RECALL_BAR, FALSE_FLAG_BAR, MOCK_FACTS, MOCK_SHIFT, LIMIT, FLAGGED; overridable LIMIT only; SONGS is not overridable because the old rule `SONGS if LIMIT is None else SONGS[:2]` is kept) in tools/evidence/entries/e48.cpp
- [X] T015 [US2] Implement E48 analysis and the `step --step stage1` part: set verification result from steps.json, verdicts (flagged, not checkable, parts), tallies and proportions, pass rule, statement-verdicts.json, stage 2 arm counts (stored with models, facts left out, splitter recall; mock faithful and planted labelled mock; critic with refused songs and the not-run reason), consistency totals and repeat identity, coverage, outcome and reason texts (`{:.4f}`), in tools/evidence/entries/e48.cpp
- [X] T016 [US2] Rewrite scripts/experiments/e48/analysis.py as a step list: catalog check, set verification, stage 1 calls, `entry step --step stage1` and branch on `passes`, the unchanged corpus loader and text assembly for stored, mock and critic calls, consistency calls, steps.json, `entry analyze --entry E48`; 50-120 lines (else move text assembly to `entry step --step stored-inputs` with a byte-identity test, research W5)
- [X] T017 [US2] Point tests/r6/e48/test_e48.py at the exported oracle (load path only)
- [X] T018 [P] [US2] Tests in test_m4_entries.cpp: describe census; statement splitter and labels (pinned: parts and labels per statement equal the old verdicts on the S set); refusals; call-log cases; overrides; missing required key (`totals` in consistency); raise-class case (malformed statements line); key presence
  - Note (implement): one Python harness tests/evidence/entries/m4/equiv_m4.py plus m4/CMakeLists.txt (M1-M3 precedent) replaces test_m4_entries.cpp and equiv.cmake (reversible lead decision); splitter and labels are proven through byte-identical statement-verdicts.json on the frozen set.
- [X] T019 [US2] Equivalence step in equiv.cmake: S (`studio validity critique-set write` from a non-registered seed at the set path on a planted root, LIMIT 12, 2 songs), P (planted stored items; no corpus; failing stage 1), not_estimable (set hash mismatch; no commands), technical failure, not_run; register `research.r7_equiv_e48` and `research.r7_equiv_e48_failing_verdict` (WILL_FAIL); no S estimate written into any report
  - Note (implement): S uses the frozen synthetic R6-211 set bounded by LIMIT 12 instead of a newly written critique set (no registered value is read); reversible.

## Phase 5: User Story 3 - E49 (P1)

**Independent test**: `research.r7_equiv_e49`.

- [X] T020 [US3] Implement E49 constants and `describe` (TARGET, SEED0, MAX_CASES_PER_CALL, MAX_CALLS, TIMEOUT, SONGS, ROUND5, CLASS, FAILING, PREDICATE, UNMEASURED, DEVIATIONS verbatim; overridable TARGET, MAX_CASES_PER_CALL) in tools/evidence/entries/e49.cpp
- [X] T021 [US3] Implement E49 analysis: finding classes (unknown as unclassified), calls.json (reply keys except finding_list), counterexamples.json, arm summaries with mode-specific optional keys, roundtrip census and rates, incomplete list from steps.json, predicate, expected-code match, stability, unmeasured, bounded-failure rate and `ruleOfThree` upper when no failure, coverage, outcome and reason texts, in tools/evidence/entries/e49.cpp
- [X] T022 [US3] Rewrite scripts/experiments/e49/analysis.py as a step list: binaries and catalog checks, seed documents with runner-short paths, the successive-seed loops (grammar, uniform) and byte-arm split reading only `cases` and exit codes, roundtrip calls, steps.json, `entry analyze --entry E49`; 50-120 lines
- [X] T023 [US3] Point tests/r6/e49/test_e49.py at the exported oracle (load path only)
- [X] T024 [P] [US3] Tests in test_m4_entries.cpp: describe census; mutant classes (pinned: every CLASS kind and an unknown kind map as in the old script); refusals; call-log cases; overrides; missing required key (`cases`); raise-class case; optional mode keys absent from the summary when not emitted; key presence
  - Note (implement): one Python harness tests/evidence/entries/m4/equiv_m4.py plus m4/CMakeLists.txt (M1-M3 precedent) replaces test_m4_entries.cpp and equiv.cmake (reversible lead decision); every CLASS kind and an unknown kind are planted cases of the S/P comparison.
- [X] T025 [US3] Equivalence step in equiv.cmake: S (2 dev MGL under seed-document names, 1 under the Round 5 path, TARGET 300, MAX_CASES_PER_CALL 100), P (planted replies with each finding kind; roundtrip exit 4; zero-case reply), not_estimable (no binaries; missing command; excluded call), technical failure, not_run; register `research.r7_equiv_e49` and `research.r7_equiv_e49_failing_verdict` (WILL_FAIL)
  - Note (implement): D adds one stored Round 5 MGL under tests/fixtures/round5 beside the two development songs.

## Phase 6: User Story 4 - Evidence (P2)

- [X] T026 [US4] Write docs/lab/engineering/rounds/round7/equivalence/e51.md, e48.md, e49.md: oracle sha, inputs and classes, per-field verdicts from `mg_evidence equiv`, failure-path records, constants census, required-versus-optional key census (every old silent default with its emitter citation), code-identity fields that may differ, proposed path-map rows (old path, new command, commit, test names)
- [X] T027 [US4] Source check for FR-001 (no scoring, statistics, census or classification function in the three scripts; allowed argv-text helpers by name) and the 50-120 line bound, in test_m4_entries.cpp
- [X] T028 [US4] Run the freeze check named on main (`freeze --check`) and record its OK line in each report

## Phase 7: Polish

- [x] T029 `git merge main`, commit, then one full Release ctest through the build token (`ctest --preset agent-ninja-release --timeout 900`) and the governance/docs subset; report per feature (done 2026-12-07: final merge of main 6d7c42829; under the owner's targeted-test rule of 2026-12-07, which replaces the full agent run, ran r7_equiv_e* 15/15 after fixes (E47 D bound and recorded-hash planting, E51 refused-song reference), research.r6_* 52/52, governance 282/283, docs 48/48, evidence 15/15, theory 24/24; governance.r6_gate_workflow_resume fails only in its preflight probe (no compiler or Qt kit found in the test shell), a file this branch does not touch, listed for the lead)
  - Note (implement): Owner 2026-12-07 targeted-test rule replaces the full agent ctest: feature tests, ^governance\. and ^docs\., touched areas.
- [X] T030 Confirm `grep -c "\- \[ \]" specs/940-*/checklists/*.md` is 0 and that no committed file contains an attribution line or a home path, and no test, fixture or script names out/r6-holdout or its backup

## Dependencies

- T001 gates everything after T003. T004-T007 before the story phases. US1, US2 and US3 are independent after Phase 2
  (disjoint .cpp and script files; shared test program edited in separate sections). US4 needs US1-US3.
- MG-941 shares T001-T003 and the m4 test folder.

## Parallel examples

- After T007: T008-T013 (E51), T014-T019 (E48), T020-T025 (E49) in parallel; T012, T018, T024 are [P] test sections.

## Implementation strategy

- MVP: US3 (E49, smallest analysis) proves the shared M4 test and equivalence plumbing; then US1 (largest) and US2.

## Phase 8: Convergence

- [X] T031 Capture real studio outputs of the E51, E48 and E49 calls on D inputs into tests/evidence/entries/m4/fixtures/captures/ with a sha256 manifest, and add a key-presence check that fails when an analysis reads a key no capture contains per FR-017 (missing)
  Note (2026-12-08, slot-1): done: condition9() in tests/evidence/entries/m4/equiv_m4.py (EP.Captures.check) verifies the manifest hashes and fails when a key in the KEYS table (every studio key e51.cpp, e48.cpp and e49.cpp read) is in no capture; condition9_planted() removes one key and must see the check fail. Keys the real product emits only on defect paths (fuzz finding_list kind/stage/index) are proven against the output_schema of the real help capture (reversible lead decision: the clean product never emits a finding).
- [X] T032 Add one planted raise-class case per entry to research.r7_equiv_e51/e48/e49 (a malformed label file, statements line or reply shape that made the old script raise) showing the run fails with the old unit class per FR-019 and SC-003 (missing)
- [X] T033 Add the planted extra and reordered call cases (`call_log_difference` kinds `extra` and `reordered`) to the M4 harness per SC-003 (partial)
