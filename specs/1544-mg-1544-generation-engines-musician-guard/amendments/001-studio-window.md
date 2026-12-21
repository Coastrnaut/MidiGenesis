# Amendment 001: AC-1 in the studio window (a late preview is never shown)

**Date**: 2026-12-12 | **Branch**: `feat/b1000-studio-edit-2` | **Scope**: only the Generators panel. The rest of MG-1544 stays with
the macOS lane; spec.md, plan.md and tasks.md are unchanged.

## What was wrong

The preview ran in the window itself. The window stood still until it was done, so nobody could stop a slow one, and there was no
late result to drop.

## Scenarios

1. **Given** a preview that takes long, **When** the person presses Stop, **Then** the status says "Preview discarded" and the
   result never appears, also after the engine has finished.
2. **Given** the same, **When** the person chooses another strategy, **Then** the result of the first never appears.
3. **Given** the same, **When** the person starts another preview, **Then** only the result of the new one appears.
4. **Given** the same, **When** the panel is closed, **Then** the studio closes it safely and the song is unchanged.

## Requirements

- **W-001**: A preview started in the window MUST run beside it, so that the window stays usable.
- **W-002**: Each preview has a number. The number goes up with each new preview, on Stop and on a change of strategy. A result
  whose number is not the current one MUST be dropped and MUST NOT change the window, the status line included.
- **W-003**: Stop is available only while a preview runs, has an accessible name and can be reached with Tab.
- **W-004**: While a preview runs, Keep, Apply and Export are unavailable.
- **W-005**: Only one preview computes at a time. One that was given up before it began is not computed at all.
- **W-006**: A finished preview is the same as before this change: same notes, same fingerprint, same texts.
- **W-007**: No preview changes the song.

## Decisions

- An engine cannot be interrupted. Stop gives up its result; the next preview begins when the engine is done.
- Closing the panel waits for the engine that is running, as the variants panel does. The range is at most 64 bars.
- Changing a parameter, the seed or the song while a preview runs does not drop it: the result says which seed it belongs to, as
  a finished preview does today.
- The words "Preview discarded" appear at once when the person stops or changes strategy. When the late result then arrives it
  is dropped silently, so it cannot overwrite a newer message.
- No shortcut for Stop.

## Review of these requirements

All seven can be tested (W-001 to W-007 through the two tests below and the tests of MG-256). The wait on closing, the missing
interruption and the edits during a preview are stated. No requirement contradicts spec.md.

## Tasks

- [X] W1 Run previews on one worker with a number in src/gui/generator_browser.cpp and src/gui/generator_browser.h (W-001, W-002, W-005)
- [X] W2 Add the button `generatorStop` and its row in docs/lab/engineering/rounds/round3/ux/capability-map.md (W-003, W-004)
- [X] W3 Write `backlog.cap_0182.ac01_cancelled_preview_result_dropped` and `backlog.cap_0182.ac01_close_during_preview` in
  tests/gui/test_generator_browser.cpp; wait for the result in `keyboardPreviewCompareApplyUndo` (W-006, W-007)
- [X] W4 Register both in tests/qt/CMakeLists.txt, with rows in tests/test-audit.tsv
- [X] W5 Compile the touched targets, warnings as errors
- [X] W6 Run the tests (done: gate run at 72a288fd49, MG-1807/20261221T084856Z, 3161 of 3161 passed)
