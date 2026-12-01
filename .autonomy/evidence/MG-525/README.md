# MG-525 Playback accessibility: evidence

This was a worktree agent run on 2026-11-30, on top of MG-524 (a3f2d2d8). No screen-reader output was observed. The tests count the announcements the status label sends, and listening with NVDA or Narrator is still owner-pending.

## Logs

- `red-phase-build.log`: before the implementation, the new test failed to compile with C1083 (`transport_status.h` missing).
- `ctest-release-targeted.log`: the targeted Release suite (94/94 passed). It covers:
  - playback accessibility;
  - the export, MIDI and key-audition suites;
  - studio, transport, the keyboard action map, accessible naming and focus traversal;
  - every `ux.*`, `governance.*`, `docs.*` and research check.
- `test_playback_accessibility-output.txt`: QtTest output (8/8 functions including init and cleanup; rerun after convergence task T010 added statusNamesAnAuditionOwner: while a key audition holds the transport the status names "instrument preview", and a bar step takes the transport back for the song).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset (263/263 passed). This feature does not change core code; the run confirms the core still builds and passes.

## Defects found and fixed during the run

- **Stale song material.** A bar step on a song edited after it was loaded seeked the stale material: an empty song still "stepped". Loading the song paused now reloads whenever the song material is stale and refuses an empty song with `transport.empty`.
- **Test assumption.** The piano roll selects the first track by default. The "no track" check now clears the roll's track first.

## What the tests show

**Keyboard transport.** The four commands are Return to start (Ctrl+Home), Previous bar (`[`), Next bar (`]`) and Announce position (Ctrl+Shift+Space). Their access keys T, V, E and O are unique in the Transport menu, and the action-map test confirms keyboard.md matches.

With nothing loaded, Next bar loads the song paused at bar 2 (2.0 s at 120 BPM). Nothing sounds, and the status reads "bar 2, beat 1 of 8". From there:

- Next bar goes to 4.0 s, Previous bar to 2.0 s, and Return to start to 0.0 s.
- Previous bar at the start stays at 0.
- 20 Next bar presses stop at the last bar (14.0 s, "bar 8").
- A step while playing keeps playing.
- An empty song is refused, and the status reads "nothing to play".

**Status label.** The label:

- has the object name `transportStatus`;
- never takes focus (`NoFocus`);
- has the accessible description "Transport status" and no fixed name, so its text is its spoken name (MG-529 label policy);
- reads plain words such as "Stopped/Playing/Paused · bar b, beat n of total · track Keys", or "no track";
- follows the roll's active track.

**Focus stays put.** With focus in the track panel, the piano roll and a line edit, 12 playback updates each (3 s of mock-clock time, with the position moving) left `QApplication::focusWidget()` unchanged after every update, and after stop.

**Throttling.**

- A state change (play) is announced at once.
- During 3 s of playing, with the text changing every beat, there were at most 3 announcements and at least 2.
- Unchanged text produced at most one more announcement over 16 s of mock time, which comes from the real-time playhead.
- When stopped and unchanged, there were none.

**Announce position.** It sends exactly one announcement and shows the status text in the status bar.

## Limitations

- No real screen-reader speech was claimed or measured.
- WCAG SC 4.1.3 applies to web content; the studio follows it by analogy through Qt's accessibility events.
