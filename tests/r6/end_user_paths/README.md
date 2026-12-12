# MG-835 (R6-259) test-suite honesty and end-user failure paths

What this is: the test-suite honesty checks and end-user failure path tests.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; each check is judged by its
exit code.

Closes RP-178 F7-01, F7-02 and lead L7-04 (docs/lab/eng-support/bug-audit/area-7-coverage.md). Tests and one repository
check only; no product change. Every check here is judged by its exit code (no pass pattern).

| File | Test | What it holds |
|---|---|---|
| expect_exit.cmake | (included by exit_codes.cmake) | `mg_expect_exit`: exact exit code plus the `error:` or `usage:` line |
| exit_codes.cmake | the nine CLI error-path tests (`-DCASE=<name>`) and cli.r6_exit_codes_exact (all nine plus a planted wrong code that must fail) | the case table: command, code, message |
| test_honesty.cmake | governance.r6_test_honesty | every pass-pattern test of the configured suite has a reason in honesty-reasons.json (`mg_repo_check test-honesty`), plus a planted unlisted test |
| honesty-reasons.json | governance.r6_test_honesty | why each pass-pattern test may ignore its exit code, by program key or test-name pattern |
| test_end_user_failure_paths.cpp | gui.r6_end_user_failure_paths | approve then Edit > Undo in the window (W7-20); AI Vary from the window opens the preview only (W7-44) |
| end_user_cli.cmake | cli.r6_end_user_failure_paths | SMF edge files give their named import warning; read-only workspace commands on an empty folder refuse with exit 3 and leave it empty |
| edge/*.mid | cli.r6_end_user_failure_paths | hand-written SMF type 1 files, 96 ticks per quarter, one track each: `sysex.mid` (one SysEx), `lyric_meta.mid` (lyric meta 0x05), `unmatched_note_off.mid`, `dangling_note_on.mid`, `zero_tempo.mid` (tempo 0) |

Planted defects are made only by the harness: `-DPLANT_CODE=` (expect_exit), `-DPLANT=<case>` (end_user_cli),
`MG_R6_PLANT=no_undo|no_dialog` (GUI test), an added test in a copy of the CTest list (honesty). The runs are recorded in
.autonomy/evidence/MG-835/planted-defects.md.
