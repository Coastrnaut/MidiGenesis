# Implementation Plan: MG-3009 Arrangement structure on the plan screen: pickups kept, refrain auditioned

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

(1) Qt-free core: `SectionEditRequest` gains an optional pickup rule. When it is set to "with the section it leads into", move and duplicate treat each pickup note as belonging to the bar it leads into rather than the bar it starts in. So the pickup into the edited section travels or is copied with it, and the pickup into the following section stays with that section (the return point). The default is today's rule, so every caller that does not set it is unchanged (shorten.cpp:111 and every existing test). (2) Studio: the Section inspector sets the new rule. It gets an "Audition &refrain" button that loads an A/B pair (now and after the edit) at the first chorus of the preview, using the A/B controller pattern of MG-3779/3794.

## Technical Context

**Language/Version**: C++20; mg_core (Qt-free) for the rule; Qt 6 Widgets for the panel
**Primary Dependencies**: `previewSectionEdit` and its `BarPlan`/`Mapper` (src/arrange/section_edit.cpp:57-90, 542-610); `pickupsInto` (section_edit.cpp:345, the MG-1160 pickup rule); `SectionEditPanel` (src/gui/section_edit_panel.h); `AbAuditionController::load`, `setStartBar`, `setSideLabels`, `setBeforeLoad` (src/gui/ab_audition_controller.h); the studio shell's wiring of SectionEditPanel (studio_shell.cpp:963) and of `findingAb_` (studio_shell.cpp:1033, setBeforeLoad pairs at 1452-1453)
**Storage**: none. Section edits are not stored as requests: they commit a song through StudioDocument::apply. Stored songs are untouched
**Testing**: `core.section_edit` (mg_core_tests section_edit_check, tests/arrangement.cmake:9); mg_studio_tests test_section_edit_panel (offscreen)
**Target Platform**: Windows x64 primary; tests are offscreen and platform-neutral
**Constraints**: Qt-free core; default behaviour byte-identical; no provider calls; no metric registry rows; no menu item or global shortcut (keyboard.md unchanged; gui.menu_letters_free still runs)
**Scale/Scope**: one request field, one rule in move/duplicate, one button

## Constitution Check

- Qt-free core: the rule lives in src/arrange (mg_core) with no Qt. PASS
- Stored data replays unchanged: the field is optional with the old default, and no stored format changes. PASS
- Locks and transactional changes: the existing lock check runs on the result, so a locked pickup that moves is refused. PASS
- Accessibility: the button has a mnemonic, a spoken name and a disabled reason in words. PASS
- No artist imitation or provider use. PASS
Re-check after design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3009-mg-3009-cap-arrangement-structure-plan-screen-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/pickup-rule.md
├── contracts/refrain-audition.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/arrange/section_edit.h       # PickupRule enum, SectionEditRequest::pickups (default ByOnset)
src/arrange/section_edit.cpp                     # pickup reassignment in move/duplicate; uniform region from s-1; notices
tests/core_standalone/section_edit_check.cpp     # pickup cases, default byte-identity, planted ByOnset
src/gui/section_edit_panel.h/.cpp                # sets LeadsInto; "Audition &refrain"; setAuditionController()
src/gui/studio_shell.cpp                         # a refrain A/B controller, cancelled against findingAb_ and Compare's
tests/gui/test_section_edit_panel.cpp            # refrain audition slots
tests/arrangement.cmake, tests/qt/CMakeLists.txt # ledger test names
```

**Structure Decision**: the rule is a core change (MG-3009a); the button and audition are a studio change in the studio window slot (MG-3009b).

## Complexity Tracking

None. The estimate is about 4 h; the split is in the spec Notes.
