---
description: "Task list for MG-3009 Arrangement structure on the plan screen"
---

# Tasks: MG-3009 Arrangement structure on the plan screen: pickups kept, refrain auditioned

**Input**: specs/3009-mg-3009-cap-arrangement-structure-plan-screen-eng/ (spec.md, plan.md, research.md, data-model.md, contracts/)
**Tests**: required (`backlog.cap_3009.ac01_pickup_and_return_kept`, `backlog.cap_3009.ac01_refrain_auditioned`); written first in each story.

**Feature CTest regex**: `^(core\.section_edit|backlog\.cap_3009\.ac01_.*|test_section_edit_panel|backlog\.mg_2936\..*|gui\.menu_letters_free)$`

**Planted faults** (each must make its test fail):
- PF-1 (`backlog.cap_3009.ac01_pickup_and_return_kept`): the same move and duplicate checks run with `PickupRule::ByOnset` (the MG-437 state); the check asserts they fail (pickup stranded before the old position, return pickup carried away).
- PF-2 (same): a bar-1 move with the notice removed; the check asserts the drop is counted in `pickupsDropped` and named in the notices.
- PF-3 (`backlog.cap_3009.ac01_refrain_auditioned`): a panel whose B side is the document song; the slot asserts the two loaded fingerprints differ and rejects it.
- PF-4 (same): an audition still loaded after a document change; the slot asserts it is cancelled and the button is disabled.

**Split**: Phase 3 = **MG-3009a** (pickup rule, Qt-free core); Phase 4 = **MG-3009b** (refrain audition, studio).

## Phase 1: Setup

- [ ] T001 Read src/arrange/section_edit.cpp (BarPlan 57-71, Mapper 83-90, pickupsInto 345, previewSectionEdit 542-700), src/arrange/shorten.cpp:111, tests/core_standalone/section_edit_check.cpp, src/gui/section_edit_panel.cpp, src/gui/ab_audition_controller.h and studio_shell.cpp:963 and 1033-1034 and 1452-1453; no change

## Phase 2: Foundational

- [ ] T002 Add `enum class PickupRule : std::uint8_t { ByOnset, LeadsInto };` and `PickupRule pickups = PickupRule::ByOnset;` to SectionEditRequest, and `int pickupsMoved = 0, pickupsCopied = 0, pickupsDropped = 0;` to SectionEditSummary in include/midigenesis/arrange/section_edit.h (no field removed or reordered)
- [ ] T003 Register `backlog.cap_3009.ac01_pickup_and_return_kept` (`mg_core_tests section_edit_check pickups`, PASS_REGULAR_EXPRESSION "section_edit_check pickups: OK", TIMEOUT 300) in tests/arrangement.cmake, and `backlog.cap_3009.ac01_refrain_auditioned` (`mg_studio_tests test_section_edit_panel refrainAuditionLoadsPreview refrainAuditionDisabledReasons`, offscreen ENVIRONMENT as the MG-2936 entries, TIMEOUT 300) in tests/qt/CMakeLists.txt

## Phase 3: User Story 1 - Pickup and return point kept (P1, 3009a) MVP

**Independent test**: `backlog.cap_3009.ac01_pickup_and_return_kept`, `core.section_edit` unchanged

- [ ] T004 [US1] Add a `pickups` mode to tests/core_standalone/section_edit_check.cpp: fixture intro(4)/verse(4)/chorus(4)/bridge(4) at 4/4 with melody pickups (one eighth note in the last beat) into chorus and bridge and a drum track; cases: move chorus before verse, move chorus after bridge, duplicate chorus, move chorus to bar 1 (drop counted, notice), locked melody (section.locked), notes StayInPlace (no change), bar before the section in 3/4 (section.meter_varies); PF-1 and PF-2 as asserted failures; and a byte-identity case: every existing request run with the default rule equals its MG-437 result
- [ ] T005 [US1] Implement the rule in src/arrange/section_edit.cpp for Move and Duplicate when `r.pickups == LeadsInto` and `r.notes == FollowSection`: find pickup notes into bar s and bar e with the pickupsInto rule (drums ignored); map each by `plan.shift(target bar)` (copy with the copied range in Duplicate); start the uniform region at s-1 (and include e-1); drop notes that would fall before tick 0 and count them; add the notices of data-model.md; leave ByOnset paths untouched
- [ ] T006 [US1] Leave src/arrange/shorten.cpp:111 on the default rule and note it in a comment there

## Phase 4: User Story 2 - Refrain auditioned (P2, 3009b)

**Independent test**: `backlog.cap_3009.ac01_refrain_auditioned`

- [ ] T007 [US2] Write slots `refrainAuditionLoadsPreview` (PF-3: sides differ, start bar = chorus start - 1 or bar 1 with "no lead-in bar", song fingerprint unchanged, Alt+R presses the button, accessible name "Audition refrain") and `refrainAuditionDisabledReasons` (no preview: "Preview a change first"; no chorus: "No refrain in this song"; no controller: "No audition output"; PF-4: after a document change the pair is cancelled and the button disabled) in tests/gui/test_section_edit_panel.cpp, using an AbAuditionController on the test transport stand-in already used by the A/B tests
- [ ] T008 [US2] In src/gui/section_edit_panel.h/.cpp: set `pickups = LeadsInto` in request(); add QPushButton "Audition &refrain" (object name `sectionEditAuditionRefrain`), `setAuditionController(AbAuditionController*)`, enable rules and status words per contracts/refrain-audition.md, side labels "now" and "after the edit", cancel on document change
- [ ] T009 [US2] In src/gui/studio_shell.cpp create `refrainAb_` on `w_->transport()` and `w_->midiOutput()`, pass it to the SectionEditPanel (line ~963), and extend the setBeforeLoad pairs (lines ~1452-1453) so refrainAb_, findingAb_ and the Compare controller each cancel the other two

## Phase 5: Polish

- [ ] T010 Run `gui.menu_letters_free`; keyboard.md (tools/repo_check/data/ux/keyboard.md) is unchanged because only a panel mnemonic is added
- [ ] T011 Add rows for new tests dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted), if the filter drops them
- [ ] T012 Run the feature CTest regex through the test token; record the results in quickstart.md

## Dependencies

- T002 before T004 and T008. US2 uses the rule only through request(), so 3009b can build on 3009a's header alone.

## Parallel examples

- T004/T005 (core) with T007 (gui test) once T002 is in.

## Implementation strategy

MVP = Phases 1-3 (3009a). Then Phase 4 (3009b) and the polish.

## Phase 6: Convergence

- [ ] T013 Implement the pickup rule (`PickupRule::LeadsInto`, `pickupsMoved/Copied/Dropped`, preview notices) for Move and Duplicate in include/midigenesis/arrange/section_edit.h and src/arrange/section_edit.cpp, set it from the Section inspector's request() (src/gui/section_edit_panel.cpp), and register `backlog.cap_3009.ac01_pickup_and_return_kept` with PF-1/PF-2 and the byte-identity replay — none exists at fc642405e1, per FR-001, FR-002, FR-003, FR-004, FR-005, SC-001, SC-002, SC-003, SC-005 (missing)
- [ ] T014 Add the "Audition &refrain" button, its enable rules and "Audition out of date" cancellation to src/gui/section_edit_panel.cpp, wire a refrain A/B controller in src/gui/studio_shell.cpp, and register `backlog.cap_3009.ac01_refrain_auditioned` with PF-3/PF-4, per FR-006, FR-007, FR-008, SC-004, SC-005 (missing)
