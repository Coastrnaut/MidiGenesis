# Implementation Plan: A contextual action works on the bars that the window shows as selected

**Branch**: `feat/mg-4079-action-targets-shown-range` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4079-mg-4079-action-targets-shown-range/spec.md`

## Joined with MG-2888 (2026-12-31)

MG-2888 was written beside this feature and changes the same lines. This feature's rule (newest part, person or derived) is the one kept; it covers
MG-2888's choice number and its renewed range. From MG-2888 stays `chooseRange`: choosing the bars that are set already selects their notes again. Two
expectations of `test_mg2888_range_keeps_selection` now ask for the newest part instead of empty shared notes (FR-003 here).

## Summary

The window's shared selection remembers which of its two parts (notes or bars) the person chose last. The action's target, the menu order, the inspector and the timeline's text
follow that part. The bars bring their own tracks. A part that is only derived again (song change, branch switch, repaint) never counts as a choice.

## Technical Context

**Language/Version**: C++20; Qt 6 only in `src/gui`

**Primary Dependencies**: none new

**Storage**: none; view state only

**Testing**: CTest: a core check (`mg_core_tests`) and a window test (`mg_studio_tests`, offscreen, stand-in model)

**Target Platform**: Windows x64 of record; Linux and macOS build the same code

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: no change that a person can notice; the added work is one pass over the notes of the range's tracks per action

**Constraints**: no send without the press on Create; stored records keep their form

**Scale/Scope**: 12 source files, 2 new test files, 2 test files changed

## Constitution Check

- Qt-free core: the newest part lives in `mg_core` (`timeline/selection`), the target rule in `orchestration`. Pass.
- Offline default, consent, no resend, no silent switch: nothing is sent that wasn't sent before; one refusal is added. Pass.
- Locks: they are honoured earlier (FR-006), never bypassed. Pass.
- Stored records and fingerprints: unchanged (FR-009). Pass.
- No new Python, no new dependency, no co-author lines. Pass.

Checked again after the design: no change.

## Design

1. **Selection** (`include/midigenesis/timeline/selection.h`, `src/timeline/selection.cpp`): `SelectionPart {None, Notes, Range}`, `newest()`, `gesture()`. `setRange` and `setNotes`
   take a `SelectionCause`: `Person` (the default) makes the part newest, `Derived` doesn't. An empty part can't be newest: the other part takes over. A person's choice of what is
   already selected notifies when it changes the newest part.
2. **Derived setters**: `src/gui/timeline_view.cpp` (range after a song change) and `src/timeline/selection_carry.cpp` (branch switch) use `Derived`.
3. **Roll gesture** (`src/pianoroll/gesture.cpp`): a result says `chose` when the person selected something, also when nothing changed. Moving the cursor alone and pressing a note
   that is already selected don't say it; the release without a drag does.
4. **Roll view and editor** (`src/gui/pianoroll_raster.*`, `src/gui/pianoroll_edit.*`): a new signal `selectionChosen` next to `selectionChanged`. The editor publishes the first as
   `Person`, the second as `Derived`, and while the bars are newest a derived change isn't published. It takes over the selection of others when `gesture()` moved, and never because
   a range was derived again.
5. **Target** (`src/orchestration/contextual_actions.cpp`): `EditorContext` carries `newest` and `rangeTracks` (neither is stored). The section target of a newest range uses the
   range's tracks with a note starting in its bars. `contextTargets` lists the section first then and marks the target that was chosen; `toolbarTarget` stops there when it is
   refused for another reason than "nothing selected". `contextActionRequest` writes the range's tracks into the request.
6. **Widened** (same file, `preview`): only for the section target.
7. **Menu** (`src/gui/context_ai_actions.cpp`): entries in the order of `contextTargets`; the selection entries name their bars while the range is newest.
8. **Inspector** (`src/shell/inspector.cpp`, `src/gui/context_inspector.cpp`): the newest part is described; the findings follow the same rule.
9. **Timeline text** (`src/gui/timeline_view.cpp`): says that the bars aren't in use while notes are newest.

`tracksStartingIn` (in `timeline/range`) is the one rule for "a track with a note starting in the bars"; target and inspector both use it.

## Same place, other ids

- MG-4740 (lock check before the send) and MG-4842/4844 change the same dialog and preview; this feature doesn't touch the dialog.
- MG-4036, MG-4048, MG-4400 and MG-4443 are unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4079-mg-4079-action-targets-shown-range/
  spec.md plan.md research.md data-model.md quickstart.md tasks.md
  contracts/selection-and-words.md
  checklists/requirements.md checklists/selection-target.md
```

### Source Code (repository root)

```text
include/midigenesis/timeline/{selection,range}.h        src/timeline/{selection,selection_carry,range}.cpp
include/midigenesis/pianoroll/gesture.h                 src/pianoroll/gesture.cpp
include/midigenesis/orchestration/contextual_actions.h  src/orchestration/contextual_actions.cpp
include/midigenesis/shell/inspector.h                   src/shell/inspector.cpp
src/gui/{pianoroll_raster,pianoroll_edit,timeline_view,context_ai_actions,context_inspector}
tests/core_standalone/mg4079_newest_part_check.cpp      new core check
tests/core_standalone/context_range_check.cpp           the preview is read from the product
tests/gui/test_mg4079_action_range.cpp                  new window test
```

**Structure Decision**: the rule sits in the core; the window only passes causes in and reads the result.

## Complexity Tracking

Nothing to justify.
