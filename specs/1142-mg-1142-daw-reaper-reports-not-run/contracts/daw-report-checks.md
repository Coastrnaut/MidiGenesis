# Contract: DAW report checks and the repository-check registration

| Situation | Output line | Exit | CTest |
|---|---|---|---|
| REAPER root missing | `daw_reaper_reports: NOT RUN (local evidence not available: <arg>; not in git)` | 77 | Not Run |
| Ableton root missing | `daw_ableton_reports: NOT RUN (local evidence not available: <arg>; not in git)` | 77 | Not Run |
| Ableton: every checked run pending | `daw_ableton_reports: NOT RUN (no Live run has reports: <arg>)` | 77 | Not Run |
| Root exists, no run directories | `no ... run directories under <arg>` | 1 | Failed |
| Compared, no unexplained disagreement | `daw_..._reports: OK` | 0 | Passed |
| Disagreement, missing report, sha, stale record, newest REAPER run < v2 | `daw_..._reports: FAILED` | 1 | Failed |

`mg_add_repo_check(... [SKIP_RETURN_CODE <n>])` sets the CTest SKIP_RETURN_CODE property. RepoCheckDriver.cmake exits
77 when the check exits 77 (CMake >= 3.29), otherwise FATAL_ERROR on any non-zero exit as before.
