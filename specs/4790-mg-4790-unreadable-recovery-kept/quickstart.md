# Quickstart: MG-4790

> Written for the first design. MG-4496 and MG-4877 on main deliver it in another form: see "State on main" in [spec.md](spec.md). Only the test
> `unreadableFileSurvivesSaveAndClose` in tests/gui/test_recovery_journal_kept.cpp comes from this feature.

Configure once (new source and test files), then build `mg_core_tests` and `mg_studio_tests` (Release, through the build token). Offscreen:

```text
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.recovery_journals|test_mg4790_unreadable_recovery_kept|test_mg4877_window_journals|test_recovery_journal_kept|test_autosave_failure_notice|test_other_song_asks|test_save_keeps_the_song|test_studio_shutdown)$"
```

Expected: all pass. Every file lies in a temporary folder of the test.

## Plants (each one alone, then taken back)

| Plant | Change | Red |
|---|---|---|
| J1 | unreadable files are not named (the fault at 9c3edf840f) | `keptThroughWorkSaveAndClose` |
| J2 | named, but not renamed | `keptThroughWorkSaveAndClose` |
| J3 | the new name may replace a file | `core.recovery_journals`, "no file is replaced" |
| J4 | a file that can't be opened now is renamed too | `aFileInUseKeepsItsName` |
| J5 | a file that another window holds is renamed | `core.recovery_journals`, "a held file stays" |
| J6 | a file that can be read again is renamed | `core.recovery_journals`, "never renamed" |
| J7 | the file is deleted (the loss at 9c3edf840f) | `keptThroughWorkSaveAndClose` |
| J8 | the way back to the newer version is left out | `keptThroughWorkSaveAndClose` |

By hand: put any text file as `recovery.mgj` into a scratch data folder, start the studio with it, read the message, look at the folder.
