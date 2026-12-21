# Amendment 002: the preview says what the guard would change

**Date**: 2026-12-12 | **Branch**: `feat/b1000-studio-edit-2` | **Scope**: only the Generators panel. The guard and its rules stay with
the macOS lane, which is repairing them; it is off by default.

## Scenario

**Given** a preview of a pad or bass strategy whose line stays on one pitch, **When** the preview is shown, **Then** the panel says why the
guard would act (bars and pitch) and what it would change, and nothing is changed.

## Requirements

- **W-008**: After a pad or bass preview in which the guard finds something, the panel MUST show the reason with bars and pitch and the
  change with bars and pitches; at most four entries of each, then a count. Without a finding nothing is shown.
- **W-009**: The panel MUST NOT apply the guard. Preview, candidates, Apply, Export and the song keep the notes of the engine. There is no
  button for it while the guard's rules are being repaired.
- **W-010**: The note MUST say that a held or repeated note can be intended. Engines with "pedal" or "drone" in their id get no note, as in
  the guard itself.

## Decisions

- The note uses the guard's own two functions, so it follows the macOS repair of the rules without a second copy. When engines get a mark
  for "holds its note", the id test here must be replaced by that mark (one line in `GeneratorBrowserPanel::guardNote`).

## Review of these requirements

All three can be tested by the test below. No requirement contradicts spec.md (the guard changes nothing by default).

## Tasks

- [X] W7 Show the note in src/gui/generator_browser.cpp and src/gui/generator_browser.h, with its row in docs/lab/engineering/rounds/round3/ux/capability-map.md (W-008 to W-010)
- [X] W8 Write `backlog.cap_0182.ac02_guard_shows_and_never_acts` in tests/gui/test_generator_browser.cpp and register it in tests/qt/CMakeLists.txt
- [X] W9 Compile the touched targets, warnings as errors
- [X] W10 Run the test (done: gate run at 72a288fd49, MG-1807/20261221T084856Z, 3161 of 3161 passed)
