# MG-520 Piano key audition: evidence

Worktree agent run on 2026-11-30, on top of MG-519 (3eb5838). This run also includes the MG-515 follow-up fix: a locked track's program box now refuses changes.

## Logs

- `red-phase-build.log`: `test_key_audition` failed to compile (C1083: `key_audition.h` missing).
- `red-phase-test_edit.txt`: the new locked-program check failed before the fix. `setTrackProgram` accepted a locked track; the failing assertion was `!locked.ok()`.
- `configure.log`, `build-release.log`: Release (/W4 /WX) built clean.
- `ctest-release-targeted.log`: 26/26 passed. Suites: key audition, edit, studio, transport, instrument, track mixer, workbench, meters and streaming.
- `ctest-release-full.log`: the full Release suite passed 534/534.
  - The first full run failed `test_focus_traversal` and `ux.usability_baseline`. Wrapping the roll and strip in `pianoRollArea` renamed the central focus region. Also, in the offscreen layout the centre is only 4 px wide, so the strip took all of it and the roll had no visible region.
  - Fixes: keyboard.md and the focus-traversal expectation now name `pianoRollArea`, and the strip hides itself when its area is narrower than 160 px. Both suites then passed (`ctest-release-fix.log`), and the UX inventory was regenerated.
- `test_key_audition-output.txt`: QtTest output, 8/8 functions passed.
- `stability-repeat.log`: 10 repeated runs, 0 failures.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset passed 250/250, including the core `setTrackProgram` lock check.

## What the tests show

- A key plays its pitch with the active track's GM program and channel, through the shared transport (owner instrument_preview, label "key audition"). Release stops it and releases the transport.
- After every stop path, the transport is idle and the next audio read is silent. The stop paths are release, focus loss, Escape, application deactivation, another owner (the song), hide, mouse release outside the key, and destruction of the auditioner.
- Gliding between keys retriggers the note.
- Pitches outside 0..127 are ignored.
- Notes are finite: at most 4 s plus the release.
- Repeated presses of the same key render once (MG-518 cache).
- The song and the undo history are unchanged.
- Keyboard access:
  - Up and Down move the focused key, and Space or Enter auditions it while held.
  - Auto-repeat does not retrigger.
  - While the strip is focused, Space is not taken by the Play shortcut.
  - The accessible name, and the description naming the focused key, are set.
- The strip follows both the legacy roll rows and an MG-407 layered-roll viewport.
- On a locked track the program box is disabled. A programmatic change is refused (`edit.locked`) with no undo step, and the tooltip says the track is locked. An unlocked track's program change is one undo step.

## Not changed or claimed

- The track panel's channel box has the same lock gap. It is reported to the lead and was not changed here.
- No speaker or listening result is claimed. The owner's device check is still pending.
