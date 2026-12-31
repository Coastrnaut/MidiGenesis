# Tasks: Vary a theme in one section, and label melody candidate scores (MG-2370)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 42, 43, 1415 and 2242 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 2 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: spec.md, plan.md, data-model.md, contracts/override-theme-transforms.md
**Feature CTest regex**: `^backlog\.r8_097\.ac0[12]$`; targeted with `^core\.mgl_theme_follow$`, `^test_orch_melody$`,
`^mgl\.`, `^governance\.interface_index$`
**Planted faults** (each must turn a test red):
- PF-1: MG-205/MG-617 behaviour (override transforms ignored) -> ac01's chorus +5 check fails.
- PF-2: transforms applied to every section of the track -> ac01's verse-unchanged check fails.
- PF-3: the formatter drops the transforms -> ac01's text round-trip fails.
- PF-4: `theme_transforms` written as an empty array when unset -> ac01's byte-identity of a plan without transforms fails.
- PF-5: label missing on revision candidates -> ac02 fails on the revision kind.
- PF-6: score weights changed (for example 0.4/0.4/0.2) -> ac02's independent recomputation fails.

## Phase 1: Setup

- [x] T001 (gate 32; night B3) Register `backlog.r8_097.ac01` in tests/core/CMakeLists.txt after `core.mgl_theme_follow` (line 42): `mg_test_program(mg_core_tests mg2370_override_transform_check core_standalone/mg2370_override_transform_check.cpp)`, link mg_core, `mg_apply_flags`, PASS_REGULAR_EXPRESSION "mg2370_override_transform_check: OK".
- [x] T002 (gate 32; night B3) Register `backlog.r8_097.ac02` in tests/qt/CMakeLists.txt beside `backlog.mg_3076.*` (line 648): `add_test(NAME backlog.r8_097.ac02 COMMAND mg_qt_tests test_orch_melody scoreBasisAndComponents)` with the same TIMEOUT 300 and PATH/QT_QPA_PLATFORM=offscreen/QT_PLUGIN_PATH environment.

## Phase 2: User Story 1 - vary the theme in one section (P1)

- [x] T003 (gate 32; night B3) [US1] Write tests/core_standalone/mg2370_override_transform_check.cpp: a plan in C major, 4/4, sections VERSE and CHORUS of 2 bars each, theme MAIN of exactly 2 bars (8 quarter notes, no FOLLOW HARMONY so the shift is exact), track LEAD { THEME MAIN IN CHORUS { THEME MAIN TRANSPOSE 5 } }; compile; chorus notes = verse notes + 5 note for note; verse equal to the plan without the override; theme and phrase counts equal; format -> parse -> format equal, and MGL JSON write -> read equal; the same plan without transforms formats and compiles byte-equal to a plain MG-617 override (PF-4); `FRAGMENT 9..12` on an 8-note theme refused with the phrase-item diagnostic code at `/tracks/0/overrides/0/theme_transforms/0`; JSON `theme_transforms` without `theme` refused with `mgl.schema.type`; the cell origin reads `theme:MAIN TRANSPOSE 5` (PF-1..PF-4).
- [x] T004 (gate 32; night B3) [US1] Add `std::vector<MotifTransform> themeTransforms;` to `SectionOverride` in include/midigenesis/mgl/ast.h:221 and to the cell in include/midigenesis/mgl/arrangement.h:69; copy it in src/mgl/arrangement.cpp:428 when the override THEME applies.
- [x] T005 (gate 32; night B3) [US1] Parse transforms after the override THEME name in src/mgl/parser.cpp:1375 with the phrase-item loop (`while (isTransformWord()) transform(...)`, parser.cpp:1124), paths `<override>/theme_transforms/<k>`.
- [x] T006 (gate 32; night B3) [US1] Write them in src/mgl/format.cpp:300 after `THEME <name>` in the phrase-item form; read and write `theme_transforms` in src/mgl/ast_json.cpp (allowed key list line 579, reader as at line 231, writer at line 1020 only when non-empty; without `theme`: `typeError(..., "theme_transforms needs a theme", ...)`).
- [x] T007 (gate 32; night B3) [US1] In src/mgl/compiler.cpp (theme cell, ~line 879): when the cell has transforms, copy `*material`, apply each with `applyTransform` (src/mgl/motif.cpp:65, plan key as for phrase items), report a failure with the phrase-item code at `overrideThemePath(ts, sec.name) + "_transforms/" + k`, tile the copy, keep the base motif identity, and append the written transforms to `out1.origin`; FOLLOW HARMONY then applies as today.
- [x] T008 (gate 32; night B3) [US1] Add the row `override.theme_transforms` (K::Field, `/tracks/*/overrides/*/theme_transforms`, example `IN CHORUS { THEME MAIN TRANSPOSE 5 }`, R::Compiled, "MG-2370") in src/mgl/coverage.cpp after `override.theme` (line 129), and the grammar line in the MGL reference docs (docs/mgl).

## Phase 3: User Story 2 - candidate score basis (P1)

- [x] T009 (gate 32; night B3) [P] [US2] Add `inline constexpr const char* kMelodyScoreBasis = "model estimate, not listening";` and `std::string scoreBasis = kMelodyScoreBasis;` on `MelodyCandidate` in include/midigenesis/orchestration/melody_specialist.h; no change to the score formula (src/orchestration/specialists/melody_specialist.cpp:140) or `melodyProposal` (:613).
- [x] T010 (gate 32; night B3) [US2] Add slot `scoreBasisAndComponents` to tests/unit/test_orch_melody.cpp (declare in the class): for hooks, phrase arcs, contrasts and revisions, every candidate has `scoreBasis == "model estimate, not listening"`; recompute expectancy with `gen::expect::lineExpectancy` (include/midigenesis/generators/melodic_expectation.h:43) over notes 2..n, leap recovery and the stable ending (degree 0, 2 or 4 of the key's scale) from the pitches, compare to the stored parts and to score = round4(0.5e + 0.3lr + 0.2s); the order equals the order by recomputed score then id; a revision theme with one unrecovered leap has stored leap recovery < 1 (PF-5, PF-6).

## Phase 4: Polish

- [x] T011 (gate 32; night B3) Run the targeted tests; confirm the existing MGL goldens, `core.mgl_theme_follow` and `test_orch_melody` slots unchanged, and the session/proposal goldens unchanged (rationale text not touched).

## Dependencies

T001-T002 first; US1 (T003-T008) and US2 (T009-T010) are independent; T011 last.

## Parallel examples

T009 beside T004-T007.

## Implementation strategy

MVP is US1. Proposed split: MG-2370a = US1 (about 2 h), MG-2370b = US2 (about 1 h). No research ruling needed.

## Phase 5: Convergence

- [ ] T012 Surface `MelodyCandidate::scoreBasis` ("model estimate, not listening") where a person or agent reads a melody candidate (no product output carries it today: the specialist stage keeps only the first candidate as a proposal, src/orchestration/specialists/specialist_stage.cpp:168-170, whose rationale is unchanged by design), with a gate test on that output, per FR-003 / US2 (partial)
