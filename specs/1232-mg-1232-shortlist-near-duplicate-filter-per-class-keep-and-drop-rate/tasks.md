# Tasks: Shortlist near-duplicate filter per-class keep and drop rates (MG-1232)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/shortlist-classes.md](contracts/shortlist-classes.md)

## Phase 1: Setup

- [X] T001 Confirm the lab build target and the lab test tool build in the slot (`lab_tool` in tests/catalog/CMakeLists.txt)

## Phase 2: Foundational

- [X] T002 Declare `bool shortlistAdmits(const SemanticDescriptor& d, const std::vector<SemanticDescriptor>& kept, double threshold, double* nearest)` in include/midigenesis/generators/discovery_lab.h (drops a member strictly closer than the threshold to any kept item; the first member is always admitted; nearest = 1.0 when nothing is kept)
- [X] T003 Implement it in src/generators/discovery_lab.cpp and call it from `runLabCycle`'s shortlist loop with `kNearDuplicateDistance` (same decisions as before, FR-001, FR-007)

## Phase 3: User Story 1 - per-class counts (P1)

**Independent test**: `catalog.lab_shortlist_classes` prints the class rows.

- [X] T004 [US1] Build the planted set in tests/tools/lab_tool.cpp: anchor D4 F4 A4 G4 F4 E4 D4 C4 D4 E4 F4 G4 A4 Bb4 A4 G4 (eighths, velocity 90), `octave_up` +12, `octave_down` -12, `up_fourth` +5, `inversion` p' = 2*p0 - p, `retrograde` (pitch order reversed on the same onsets)
- [X] T005 [US1] Add `lab_tool shortlist-classes [--threshold X]` in tests/tools/lab_tool.cpp: descriptors in the catalog fixture context, members in the fixed order, per-member and per-class lines with three-decimal numbers and `n/a` for an empty class (contract)
- [X] T006 [US1] Register CTest `catalog.lab_shortlist_classes` in tests/catalog/CMakeLists.txt (pass text: two class rows, `inversion pair kept: yes`, `shortlist classes: ok`)

## Phase 4: User Story 2 - verdicts and planted defect (P1)

**Independent test**: `catalog.lab_shortlist_classes_planted` (threshold 1.01) must fail with the inversion verdict.

- [X] T007 [US2] Print `inversion pair kept: yes|no (FAIL)`, `transposed near-copies dropped: all` or one `filter miss: <member> kept at distance <d>` line per kept transposed copy; exit 1 when the inversion pair is not kept or no near-copy is dropped, 2 on a bad threshold (not a number in 0..2) in tests/tools/lab_tool.cpp
- [X] T008 [US2] Register CTest `catalog.lab_shortlist_classes_planted` running `--threshold 1.01`, expecting exit 1 and `inversion pair kept: no (FAIL)` (PASS_REGULAR_EXPRESSION on the FAIL text, so a crash or a silent exit 1 does not pass) in tests/catalog/CMakeLists.txt

## Phase 5: Polish

- [X] T009 Run `catalog.lab_shortlist_classes*` and `catalog.discovery_lab` (committed cycles still reproduce, FR-007) and record the measured class rows in specs/1232-.../evidence.md

## Dependencies

T002-T003 before T005; T004-T005 before T006-T008; T009 last. US1 and US2 share the tool command (same file), so they run in order.

## Implementation strategy

MVP = US1 (class rows); US2 adds the verdict lines and the planted defect in the same command.
