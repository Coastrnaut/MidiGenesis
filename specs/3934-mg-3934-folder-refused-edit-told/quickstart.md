# Quickstart: MG-3934

Build the targets `mg_core_tests` and `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "workspace_autosave|test_refused_edit_told|test_studio_autosave|test_roll_region_lock|test_classic_lock_rule"
```

Expected: all pass. By hand: open a song folder, lock a section, change one of its chords in the harmony lane. The lane names
the section. Then open the same folder in a second program that writes, edit in the studio at the same time, and read the
notice.

Planted faults, one at a time, each taken back afterwards:

1. `StudioDocument::apply` without `locksAllow`: `lockedChordAndValidNote` fails.
2. `MainWindow` without the connection of `editsTakenBack`: `anotherWriterTakesEditsBack` fails.
3. `finishAsync` clears the waiting list on `ws.bridge.noop`: `realEditBesideNoChange` and the core check fail.
4. `MainWindow::build` without the question of MG-2213 (`setLockWarningConfirm`): `changedKeyOverLocks` fails.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3934-results.md`.
