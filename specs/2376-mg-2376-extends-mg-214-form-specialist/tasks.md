# Tasks: Form returns across instruments, open prechorus endings and labelled form estimates (MG-2376)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/form-extensions.md, quickstart.md
**Feature CTest regex**: `^backlog\.r8_103\.ac0[1-3]$` (targeted with `^test_orch_form$` and `^cli\.r6_studio_adherence$`)
**Planted faults** (each must make its test fail, then be reverted):
- PF-1 (ac01): theme-return comparison restricted to the same track (MG-214 per-track rule) -> the cross-instrument coda is not met.
- PF-2 (ac02): `formDeviceFromName("open")` returns nullopt (MG-214 four devices) -> the open request is refused.
- PF-3 (ac02): the revision replaces the chord in the shared harmony -> notes outside the prechorus change.
- PF-4 (ac03): `metrics_label` omitted from `formReviewToJson` -> the label assertion fails.

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/mg2376_form_extensions_check.cpp with modes `ac01`, `ac02`, `ac03`, printing `mg2376_form_extensions_check: OK` on success; original inline fixtures only (PPQ 96, 4/4).
- [ ] T002 Register `backlog.r8_103.ac01..ac03` in tests/adherence.cmake with `mg_test_program(mg_core_tests mg2376_form_extensions_check ...)`, PASS_REGULAR_EXPRESSION `mg2376_form_extensions_check: OK`, TIMEOUT 300; add the three names, sorted, to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them, and a reviewed entry to tests/r6/end_user_paths/honesty-reasons.json for the new driver.

## Phase 2: Foundational

- [ ] T003 Add `std::optional<std::string> themeReturn` to `SectionRequest` in include/midigenesis/analysis/structure_adherence.h ("optional string, <= 64 chars"; absent = old route).

## Phase 3: User Story 1 - theme return on another instrument (P1)

**Independent test**: ac01 fixture A (piano theme), B (new), coda (theme on strings, transposed, piano silent).

- [ ] T004 [US1] Implement the cross-track comparison in src/analysis/adherence/theme_return.cpp (new): MG-214 events (bar in section, offset in bar, pitch minus the track's lowest pitch in the section) over the shared bars, Jaccard per (source, carrier) pitched pair, drums excluded, best pair by similarity then source index then carrier index, `exact` when absolute pitches match, "no pitched notes" when the target has none.
- [ ] T005 [US1] Accept `theme_return` in `sectionFrom()` of src/analysis/adherence/brief_parse.cpp (known-field set, string <= 64 like `motif_return`).
- [ ] T006 [US1] In `evaluateStructureAdherence()` of src/analysis/adherence/structure_adherence.cpp refuse a label that is unknown, the section itself or a later section with `adherence.bad_request` (exit 5 through src/cli/adherence_cli.cpp), and emit the soft item `section.theme_return` with the contract's requested/actual strings, met at similarity >= 0.8.
- [ ] T007 [US1] ac01 in the check: met on the coda with carrier `strings`, source `piano`, similarity >= 0.8; not met on an unrelated coda with the best pair named; refusal for a later section; a brief without `theme_return` gives JSON byte-identical to the pre-feature output; parity: for a single-track fixture the similarity equals `orch::formSectionSimilarity`; a 200-bar, 16-track score finishes under 1 s. Plant PF-1, see it fail, revert.

## Phase 4: User Story 2 - open prechorus (P1)

**Independent test**: ac02 inline MGL plan intro/verse/prechorus/chorus, prechorus harmony shared with the verse and ending on `I`, bass on chord roots.

- [ ] T008 [US2] Add `FormDevice::Open` and the name `open` in include/midigenesis/orchestration/form_specialist.h and `formDeviceName`/`formDeviceFromName` in src/orchestration/specialists/form_specialist.cpp; extend the unknown-device message to list `open`.
- [ ] T009 [US2] Implement the open branch of `proposeForm()` in src/orchestration/specialists/form_specialist.cpp: refusals (last section, no harmony, already open, reference/track/strategies given -> `orch.form.bad_request`; locked section or a harmony LOCK covering the last bar -> `orch.form.locked`); copy the HarmonyStmt to `<name>_open_<section>`, last bar chords {"V"}, CadenceGoal{"half", lastBar}, point the SectionStmt at it; `detail::planDryRun`; confirm by the last ChordEvent starting in the section not rooted on the tonic of the key in force there, and the notes outside the section identical (the climax branch's loop); candidate fields per data-model.md (`strategy` "half_cadence", id `form-1-open-s<seed>`).
- [ ] T010 [US2] ac02 in the check: confirmed candidate; export the dry-run project to song.mid with the existing SMF writer, re-read it, and assert the lowest note starting in the prechorus's last bar has the dominant's pitch class (the tonic's before); verse notes identical; refusals for an already-open prechorus, the last section and a locked prechorus. Plant PF-2 and PF-3, see each fail, revert.

## Phase 5: User Story 3 - estimate label (P2)

- [ ] T011 [US3] Add `j["metrics_label"] = "registry estimates (MG-273 metrics), not quality or listening"` in `formReviewToJson()` of src/orchestration/specialists/form_specialist.cpp.
- [ ] T012 [US3] ac03 in the check: the label is present and exact for a review with metrics and for one with none; metric values equal the registry's values computed on the same score. Plant PF-4, see it fail, revert.

## Phase 6: Polish

- [ ] T013 Document `theme_return` and the `section.theme_return` item in docs/cli/README.md (section "## Adherence") and the `open` device in the header comment of include/midigenesis/orchestration/form_specialist.h; never edit the gated specs/214-mg-214-form-specialist folder.
- [ ] T014 Run the targeted tests through the test token: `ctest --preset agent-ninja-release -R "^backlog\.r8_103\.|^test_orch_form$|^cli\.r6_studio_adherence$|^core\.metric_baseline$|^governance\.(interface_index|r6_test_honesty)$" -j 8 --timeout 900`; all MG-214 tests and adherence goldens unchanged; `core.metric_baseline` proves the registry and its generated catalog are unchanged (FR-011).

## Dependencies

T001-T003 first; US1 (T004-T007), US2 (T008-T010) and US3 (T011-T012) are independent; T013-T014 last.
Parallel: T004/T008/T011 touch different files and can run together.

## Implementation strategy

MVP = US1 (the AC the full review marked not covered first); then US2, US3. Splits if needed: US1 alone, US2+US3.
