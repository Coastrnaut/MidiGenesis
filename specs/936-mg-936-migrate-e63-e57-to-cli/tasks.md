# Tasks: Migrate E63 and E57 to the CLI with their equivalence proofs (MG-936)

**Input**: specs/936-mg-936-migrate-e63-e57-to-cli/ (plan.md, spec.md, research.md, data-model.md, contracts/)
**Prerequisites**: G1 (MG-907, MG-909), the M1 entry command files, G4 (MG-923, brief_adherence core) on main. Implementation starts only after `git merge main` brings G1, M1 and G4.
**Tests**: required by the spec (FR-009, FR-010, SC-005).

## Phase 1: Setup

- [X] T001 Merge main, reconfigure (`cmake --preset windows-msvc-ninja`), record the oracle commit (last commit before scripts/experiments/e63 or e57 change) in specs/936-mg-936-migrate-e63-e57-to-cli/quickstart.md — done in the shared setup commit 28ac6f3b5 (merge 86e9420a6; oracle rev 1395999ce in the CTest fixture evidence.r7_oracle_wave2)
- [X] T002 [P] Capture real `lab arm --arm P-text` and `adherence` envelopes on two tuning prompts (P001, P002) at one dev seed, and one `snapshot` of a dev plan, into tests/evidence/entries/e63/real/ and tests/evidence/entries/e57/real/ with sha256 manifests (condition 9) — done: one development tuning prompt (P001) and pop.mgl suffice for key presence (lab arm, adherence, snapshot, reproduce)

## Phase 2: Foundational

- [X] T003 Create tools/evidence/entries/attributes_common.h/.cpp: readRealised (key; tempo float or null; metre), sattolo derangement over PyRandom(20261203) with randrange(i), keyMiss classes, neutral plan text, Python round(x, 6), CPython NormalDist inv_cdf (AS241) — done header-only (attributes_common.h, revision 5); the normal quantiles are the Python 3.12 constants
- [X] T004 Unit cases for attributes_common in tests/evidence/entries/test_entries.cpp: derangement equals the old e57 `derangement` on the 30 tuning ids and 40 held-out-shaped ids; round and inv_cdf goldens from Python values written as constants — superseded by revision 6: the rules are pinned by the P equivalence against the oracle (every Sim case byte-identical), not by test_entries.cpp cases

## Phase 3: User Story 1 - E63 as a short list of steps (P1)

**Goal**: E63 step list and `entry analyze --entry E63`. **Independent test**: 50-120 lines; source scan (no E57 import); planted-root run equals the old files.

- [X] T005 [US1] Create tools/evidence/entries/e63.cpp: constants table (SEEDS, CHECK_SEED, MARGIN, RESAMPLES, BOOT_SEED, MAX_PROMPTS, E57_CHECK, ATTRS, E57_RESULT, E57_STATEMENT, RAW_TABLE_NOT_REPRESENTABLE, DEVIATIONS verbatim; overridable MAX_PROMPTS, SEEDS, RESAMPLES, E57_CHECK) and describe; register E63 — done
- [X] T006 [US1] In tools/evidence/entries/e63.cpp rebuild seed rows from steps.json and recorded `lab arm`/`adherence` files (statuses, exit codes, grammar, defaulted), verdicts via labAttributeVerdicts(e63), key_miss and tempo_miss, prompt rows, derangement and deranged values — done (verdicts ported literally; key_met via MG-923 attributeKeyMet)
- [X] T007 [US1] In tools/evidence/entries/e63.cpp compute coverage table (majority of seeds, Wilson), misses, secondaries (Wilcoxon + HL matched minus deranged; per-source two-set bootstrap; Holm step-down flags), the E57 check from --root E57_RESULT (of_record only), the primary (two-set RandomStream bootstrap, quantile7, p, MDE, round 6) and outcome branches; write prompts.json (no text), derangement.json, result.json — done; E57 check reads steps.json `e57.recorded` written by the step list (revision 3, no --root)
- [X] T008 [US1] Rewrite scripts/experiments/e63/analysis.py as the step list (hash check and sealed lookup via corpus.py, `ctx.check`, recorded lab arm + adherence per text-attributed prompt and seed with the old temp names and exclusion reasons, E57 check calls, steps.json with sealed briefs by id only, one `entry analyze`), 50-120 lines, no import of E57's file, no network or process module — done (120 lines)
- [X] T009 [US1] Source check and planted-root run cases for E63 in tests/evidence/entries/test_entries.cpp — done in tests/r6/e63/test_e63_entry.py (revision 6)

## Phase 4: User Story 2 - E57 as a short list of steps (P1)

**Goal**: E57 step list, `entry step --step random-plans` and `entry analyze --entry E57`. **Independent test**: 50-120 lines; synthetic-cell run equals the old files.

- [X] T010 [US2] Create tools/evidence/entries/e57.cpp: constants table (PRIMARY_SEED, STAND_INS, RANDOM_SEEDS, RANDOM_PLANS overridable, MAX_ATTEMPTS, DERANGEMENT_SEED, GRAMMAR, NEUTRAL, TONICS, X8, CAUSE, DEVIATIONS verbatim) and describe; register E57 — done
- [X] T011 [US2] In tools/evidence/entries/e57.cpp implement `entry step --step random-plans`: per seed PyRandom("E57-random-SEED") candidates for attempts 1..RANDOM_PLANS x MAX_ATTEMPTS exactly as `random_plan` (MODE_STEPS keys constant, grammar harmony sentences from --root), written to steps/random-SEED-NNNN.mgl with steps/random-plans.json (sha256 per file) — superseded by revision 1: random_plan stays in the step list (the old code), no `entry step`
- [X] T012 [US2] In tools/evidence/entries/e57.cpp rebuild LLM and stand-in rows from steps.json and recorded files, judge via labAttributeVerdicts(e57) plus genre, key_miss; random baseline tallies; comparisons (ITT, per protocol, Wilson round 6, b, c); shuffled control; key misses, genre, by-construction; X8 rows; grammar per arm; outcome; write realisations.json, comparisons.json, controls.json, x8.json, result.json — done
- [X] T013 [US2] Rewrite scripts/experiments/e57/analysis.py as the step list (missing sources and cell loader via corpus.py, recorded snapshot + adherence per bindable cell, stand-ins lab arm + adherence, random-plans step then the attempt loop with reproduce/snapshot/adherence, steps.json, one `entry analyze`), 50-120 lines — done (119 lines)
- [X] T014 [US2] Source check and synthetic-cell run cases for E57 in tests/evidence/entries/test_entries.cpp; the random-plans candidates equal a fixture of the old `random_plan` sequence (first 20 attempts per seed, generated once from the oracle and pinned by sha256) and the MODE_STEPS key constant equals corpus.py's (FR-006, research R5) — done in tests/r6/e57/test_e57_entry.py (revision 6); the random plans are the old code, so the P call logs (temp plan names, 30 kept per seed) pin the sequence

## Phase 5: User Story 3 - Equivalence, constants and pinned behaviours (P1)

- [X] T015 [US3] Planted recorded files under tests/evidence/entries/e63/planted/ and e57/planted/ re-expressing the old Sim cases (E63: support, contrary, null, round1, crash, refusal, missing holdout, recorded E57 equal and dry; E57: support, P-hint key change, crash, absent sources, sha256 mismatch) — done as P equivalence on the old Sim cases (two runner contexts, entry_sim.compare), revision 6
- [X] T016 [US3] Equivalence steps in tests/evidence/entries/equiv_entry.cmake for E63 (D tuning and committed held-out prompts, stand-in holdout, bounded oracle with the old line replacements) and E57 (S synthetic corpus, RANDOM_PLANS 2 both sides), compared by `mg_evidence equiv compare`; assert no sealed brief text in steps.json or the analysis' files and no absolute path — done as the S cases of the entry tests (runner on planted roots, equiv compare --class S)
- [X] T017 [US3] Failure-path cases per entry (hash-mismatch recorded file, not_estimable, preflight not_run) plus the five recorded refusals and a planted extra and reordered call reported by the call-log check — done (five MG-909 refusals planted per entry; extra/reordered call records are the shared call_log_difference, pinned in research.r7_equiv_e59)
- [X] T018 [US3] Describe census tests and override refusals for E63 and E57; result-with-overrides rejection — done
- [X] T019 [US3] Pinned tests: sealed briefs never read without a verified holdout (no calls); prompt_attributes.json schema and sha256 pin; E57 primary at seed 2026 and seed 7 description only; grammar named per arm; parse misses vs key_miss kept apart; map each E63 T3 assertion to a new-code assertion — done through equivalence: the sealed case makes no call (call log equal to the oracle's), sidecar and prompt files are read by the unchanged step-list code, grammar per arm and the parse/key_miss split are fields of the identical result; the old E63/E57 assertions keep running on the oracle (research.r6_e63/r6_e57)
- [X] T020 [US3] Key-presence test over the real captures and the in-process vs `studio lab attributes --mode e57|e63` equality test — done for key presence; the in-process vs `studio lab attributes` equality is left open (reported): no in-process hook exists without a new mg_evidence verb
- [X] T021 [US3] Point tests/r6/e63/test_e63.py and tests/r6/e57/test_e57.py at the oracle export (load-path-only diff; the export holds both old scripts); register `research.r7_equiv_e63` and `research.r7_equiv_e57` (timeout 900) — done in the shared setup commit 28ac6f3b5
- [X] T021a [US3] Strict readers (FR-014): classify every studio-output key the entry C++ and the step list read as required or optional from the emitter source; list each optional key in the contract with its src file:line and omission condition and keep the old default exactly; a missing required key fails with exit 5 and a technical-failure record naming the key and recorded file; one planted missing-required-key case per entry (E63 and E57); the equivalence report classifies every old silent default (required = declared difference on planted input only; optional = default kept, cited) — done: every key read is required (contracts list emitter lines), planted missing-key cases per entry

## Phase 6: Polish

- [X] T022 Write docs/lab/engineering/rounds/round7/equivalence/e63.md and e57.md (oracle commit, inputs and classes, per-field verdicts, census, failure paths, assertion map, proposed path-map rows, the E57 class I proposal); no S estimates, sealed text or absolute paths — done
- [X] T023 Run `freeze --check` and `ctest -R "^(research\.r7_equiv_e63|research\.r6_e63|research\.r7_equiv_e57|research\.r6_e57)$"` through the build token; tick tasks — done (results in the MG-936 report)

## Dependencies

Setup -> Foundational (T003-T004) -> US1 (T005-T009) and US2 (T010-T014) in parallel -> US3 (T015-T021) -> Polish.

## Parallel examples

- T005-T009 (e63.cpp, e63 script) and T010-T014 (e57.cpp, e57 script) touch different files.
- T002 captures run while T003 is written.

## Implementation strategy

MVP = US1 (E63, which removes the E63 -> E57 script import), then US2, then the proofs; old scripts stay in git history.

## Phase 7: Convergence

- [X] T024 Record implementation revision 1 (random_plan stays in the E57 step list) and the test_e63.py oracle-E57 plant as an amendment note in spec.md per FR-001, FR-006, FR-009 (contradicts) — done (spec.md "Implementation revision (2026-12-07)")
- [X] T025 Test the in-process E57 verdicts against `studio lab attributes --mode e57` on a real P-text realisation, and pin the prompt_attributes.json schema and sha256, per FR-003 (partial) — done (research.r7_equiv_e57: verdicts and realised key/tempo/metre equal; sidecar LF sha256 pinned)
- [X] T026 Run `freeze --check` and the registered ctest set through the slot lock and token, record the results per SC-005 (partial) — done 2026-12-07 18:24 EST: freeze --check OK; evidence.r7_oracle_wave2, research.r6_e57 (23), research.r6_e63 (29), research.r7_equiv_e57 (57), research.r7_equiv_e63 (64) 5/5 passed through the slot lock and test token
