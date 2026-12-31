# Tasks: Form returns across instruments, open prechorus endings and labelled form estimates (MG-2376)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/form-extensions.md, quickstart.md
**Feature CTest regex**: `^backlog\.r8_103\.ac0[1-3]$` (targeted with `^test_orch_form$` and `^cli\.r6_studio_adherence$`)
**Planted faults** (each must make its test fail, then be reverted):
- PF-1 (ac01): theme-return comparison restricted to the same track (MG-214 per-track rule) -> the cross-instrument coda is not met.
- PF-2 (ac02): `formDeviceFromName("open")` returns nullopt (MG-214 four devices) -> the open request is refused.
- PF-3 (ac02): the revision replaces the chord in the shared harmony -> notes outside the prechorus change.
- PF-4 (ac03): `metrics_label` omitted from `formReviewToJson` -> the label assertion fails.

## Phase 1: Setup

- [X] T001 Create tests/core_standalone/mg2376_form_extensions_check.cpp with modes `ac01`, `ac02`, `ac03`, printing `mg2376_form_extensions_check: OK` on success; original inline fixtures only (PPQ 96, 4/4).
- [X] T002 Register `backlog.r8_103.ac01..ac03` in tests/adherence.cmake with `mg_test_program(mg_core_tests mg2376_form_extensions_check ...)`, PASS_REGULAR_EXPRESSION `mg2376_form_extensions_check: OK`, TIMEOUT 300; add the three names, sorted, to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them, and a reviewed entry to tests/r6/end_user_paths/honesty-reasons.json for the new driver.

## Phase 2: Foundational

- [X] T003 Add `std::optional<std::string> themeReturn` to `SectionRequest` in include/midigenesis/analysis/structure_adherence.h ("optional string, <= 64 chars"; absent = old route).

## Phase 3: User Story 1 - theme return on another instrument (P1)

**Independent test**: ac01 fixture A (piano theme), B (new), coda (theme on strings, transposed, piano silent).

- [X] T004 [US1] Implement the cross-track comparison in src/analysis/adherence/theme_return.cpp (new): MG-214 events (bar in section, offset in bar, pitch minus the track's lowest pitch in the section) over the shared bars, Jaccard per (source, carrier) pitched pair, drums excluded, best pair by similarity then source index then carrier index, `exact` when absolute pitches match, "no pitched notes" when the target has none.
- [X] T005 [US1] Accept `theme_return` in `sectionFrom()` of src/analysis/adherence/brief_parse.cpp (known-field set, string <= 64 like `motif_return`).
- [X] T006 [US1] In `evaluateStructureAdherence()` of src/analysis/adherence/structure_adherence.cpp refuse a label that is unknown, the section itself or a later section with `adherence.bad_request` (exit 5 through src/cli/adherence_cli.cpp), and emit the soft item `section.theme_return` with the contract's requested/actual strings, met at similarity >= 0.8.
- [X] T007 [US1] ac01 in the check: met on the coda with carrier `strings`, source `piano`, similarity >= 0.8; not met on an unrelated coda with the best pair named; refusal for a later section; a brief without `theme_return` gives JSON byte-identical to the pre-feature output; parity: for a single-track fixture the similarity equals `orch::formSectionSimilarity`; a 200-bar, 16-track score finishes under 1 s. Plant PF-1, see it fail, revert.

## Phase 4: User Story 2 - open prechorus (P1)

**Independent test**: ac02 inline MGL plan intro/verse/prechorus/chorus, prechorus harmony shared with the verse and ending on `I`, bass on chord roots.

- [X] T008 [US2] Add `FormDevice::Open` and the name `open` in include/midigenesis/orchestration/form_specialist.h and `formDeviceName`/`formDeviceFromName` in src/orchestration/specialists/form_specialist.cpp; extend the unknown-device message to list `open`.
- [X] T009 [US2] Implement the open branch of `proposeForm()` in src/orchestration/specialists/form_specialist.cpp: refusals (last section, no harmony, already open, reference/track/strategies given -> `orch.form.bad_request`; locked section or a harmony LOCK covering the last bar -> `orch.form.locked`); copy the HarmonyStmt to `<name>_open_<section>`, last bar chords {"V"}, CadenceGoal{"half", lastBar}, point the SectionStmt at it; `detail::planDryRun`; confirm by the last ChordEvent starting in the section not rooted on the tonic of the key in force there, and the notes outside the section identical (the climax branch's loop); candidate fields per data-model.md (`strategy` "half_cadence", id `form-1-open-s<seed>`).
- [X] T010 [US2] ac02 in the check: confirmed candidate; export the dry-run project to song.mid with the existing SMF writer, re-read it, and assert the lowest note starting in the prechorus's last bar has the dominant's pitch class (the tonic's before); verse notes identical; refusals for an already-open prechorus, the last section and a locked prechorus. Plant PF-2 and PF-3, see each fail, revert.

## Phase 5: User Story 3 - estimate label (P2)

- [X] T011 [US3] Add `j["metrics_label"] = "registry estimates (MG-273 metrics), not quality or listening"` in `formReviewToJson()` of src/orchestration/specialists/form_specialist.cpp.
- [X] T012 [US3] ac03 in the check: the label is present and exact for a review with metrics and for one with none; metric values equal the registry's values computed on the same score. Plant PF-4, see it fail, revert.

## Phase 6: Polish

- [X] T013 Document `theme_return` and the `section.theme_return` item in docs/cli/README.md (section "## Adherence") and the `open` device in the header comment of include/midigenesis/orchestration/form_specialist.h; never edit the gated specs/214-mg-214-form-specialist folder.
- [X] T014 Run the targeted tests through the test token: `ctest --preset agent-ninja-release -R "^backlog\.r8_103\.|^test_orch_form$|^cli\.r6_studio_adherence$|^core\.metric_baseline$|^governance\.(interface_index|r6_test_honesty)$" -j 8 --timeout 900`; all MG-214 tests and adherence goldens unchanged; `core.metric_baseline` proves the registry and its generated catalog are unchanged (FR-011).

## Dependencies

T001-T003 first; US1 (T004-T007), US2 (T008-T010) and US3 (T011-T012) are independent; T013-T014 last.
Parallel: T004/T008/T011 touch different files and can run together.

## Implementation strategy

MVP = US1 (the AC the full review marked not covered first); then US2, US3. Splits if needed: US1 alone, US2+US3.

## Implementation notes (2026-12-22)

- Planted faults: PF-1, PF-2 and PF-4 applied together (ac01, ac02 and ac03 each failed on their own asserts), PF-3
  alone (ac02 failed: the specialist refused with orch.form.infeasible because the LEAD notes of the verse changed);
  all reverted.
- ac02 fixture: the bass is `bass_octave` (root and octave, so the lowest note is the root; `bass_root_fifth` puts the
  fifth below the root) and the shared harmony is `I | vi | IV | I`, so the new half cadence is approached by IV. A
  harmony whose next-to-last bar is already V makes the copy V -> V, which MG-152 refuses (`mgl.harm.cadence_mismatch`);
  the device then returns `orch.form.infeasible` with that reason.
- ac03 "no known metric": a score without sections (the review stops at `orch.form.no_sections` before any metric).
- The MCP brief schema of `evaluate.adherence` (src/mcp/tools/evaluation_tools.cpp) is unchanged: the spec scopes
  `theme_return` to the JSON brief read by the adherence CLI.

## Converge table (2026-12-22, per the analyze/converge ruling)

Read spec, plan, tasks, contracts/form-extensions.md, the code and tests/core_standalone/mg2376_form_extensions_check.cpp.

| Item | Met by | Gap |
|------|--------|-----|
| FR-001 | src/analysis/adherence/brief_parse.cpp:63,92-95; include/midigenesis/analysis/structure_adherence.h:26; tests/core_standalone/mg2376_form_extensions_check.cpp ac01 "no field, no item" and "other items unchanged" | none |
| FR-002 | src/analysis/adherence/theme_return.cpp:20-76 (MG-214 events, every pitched pair, met at 0.8 :76); src/analysis/adherence/structure_adherence.cpp:173-181; tests/core_standalone/mg2376_form_extensions_check.cpp ac01 met / unrelated / parity with MG-214 (:175) | none |
| FR-003 | src/analysis/adherence/structure_adherence.cpp:179 (carrier, source, 4 decimals, exact); src/analysis/adherence/theme_return.cpp:75 | exact=true was never asserted: added "an untransposed return on strings is exact" (tests/core_standalone/mg2376_form_extensions_check.cpp:124-128) |
| FR-004 | src/analysis/adherence/structure_adherence.cpp:89-95 (unknown, self, later refused, adherence.bad_request = CLI exit 5); tests/core_standalone/mg2376_form_extensions_check.cpp:139-146 | none |
| FR-005 | include/midigenesis/orchestration/form_specialist.h:12,39; src/orchestration/specialists/form_specialist.cpp:228,234,647-672 | none |
| FR-006 | src/orchestration/specialists/form_specialist.cpp:673-700 (own copy, last bar V, half cadence at that bar); tests/core_standalone/mg2376_form_extensions_check.cpp ac02 "verse keeps the shared harmony", "prechorus owns a copy" | none |
| FR-007 | src/orchestration/specialists/form_specialist.cpp:700-725 (dry run compiles, last chord not tonic, notes outside unchanged); tests/core_standalone/mg2376_form_extensions_check.cpp ac02 song.mid dominant, notes outside unchanged | none |
| FR-008 | src/orchestration/specialists/form_specialist.cpp:649-672 (last section, no harmony, already open, locked section, locked harmony bar) | locked harmony bar and no-harmony refusals were not tested: added to ac02 |
| FR-009 | src/orchestration/specialists/form_specialist.cpp:559; tests/core_standalone/mg2376_form_extensions_check.cpp ac03 (:327, :349, values equal the registry) | none |
| FR-010 | tests/core_standalone/mg2376_form_extensions_check.cpp ac01 parity with MG-214; T014 runs test_orch_form unchanged | none |
| FR-011 | no metric registry change in the diff; tests/core_standalone/mg2376_form_extensions_check.cpp ac03 values equal the registry; T014 core.metric_baseline | none |
| FR-012 | inline fixtures, no provider; scripted mock only | none |
| SC-001 | ac01 met; PF-1 (per-track rule) failed ac01 | none |
| SC-002 | ac02 song.mid lowest bass pc 0 before, 7 after; PF-2 failed ac02 | none |
| SC-003 | ac03; PF-4 failed ac03 | none |
| SC-004 | T014 targeted run (test_orch_form, cli.r6_studio_adherence) | none |
| SC-005 | tests/core_standalone/mg2376_form_extensions_check.cpp:195-205 200 bars x 16 tracks under 1 s | none |

Converge added no implementation task; the two test gaps above were closed in the check program and rerun with this
group's targeted tests.

## Phase 7: Convergence

- [ ] T015 Reach the form specialist's `open` device from a product entry point (a CLI/MCP form proposal or the specialist stage choosing `open` for a tonic-ending non-final section), with a gated test through that entry point, per FR-005, FR-006, FR-007, FR-008, SC-002 (partial)
- [x] T016 (2026-12-30, from the log: gate MG-1807 run 20261230T185651Z at 25f1369be9, C:/GIT/MidiGenesis-tmp/evidence-backup-g29/test-product.log, sha256 53407c28ef: cli.adherence.theme_return no. 4465 Passed) Add a gated CLI test of `theme_return` through `midigenesis adherence` (or `studio adherence`): the `section.theme_return` item and the exit 5 refusal of an unknown, same or later section, per FR-001, FR-002, FR-003, FR-004 (partial) The test is tests/cli/adherence_theme_return.cmake.
