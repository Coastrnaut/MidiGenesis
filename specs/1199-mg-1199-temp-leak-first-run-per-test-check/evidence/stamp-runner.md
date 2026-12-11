# MG-1199 T002: stamp runner form

Decision: a CMake script, `tests/cmake/mg_test_stamp_run.cmake`, using `cmake_language(EXIT <code>)` to pass the exact
exit code through. No C++ launcher.

- Windows: local CMake 4.4.0; the windows-ci runner image's CMake is 3.31 or newer.
- Linux: `.github/workflows/linux-ci.yml` already refuses a CMake older than 3.29 ("linux-ci needs CMake 3.29 or newer
  (cmake_language(EXIT))"), so the runner works there.
- macOS: the macos-ci Homebrew CMake is newer than 3.29.
- Fallback: with a CMake older than 3.29, `mg_test_stamp_command()` (tests/cmake/MidiGenesisParamTests.cmake) returns
  the subject's command unchanged, no stamp is written, and governance.temp_leak re-runs every subject as before
  (never a vacuous pass).

Output pass-through: the command's stdout and stderr go to one file `<build>/temp-leak/<test>.out` (in write order),
which is then printed to stdout with `cmake -E cat`, so CTest applies the registered pass expression to the same text.
A crash or start failure (a non-numeric execute_process result) is printed and exits 1.

Wrapping: add_test cannot change a command after registration and TEST_LAUNCHER applies only to target executables,
so each of the 18 subject registrations calls `mg_test_stamp_command(<test> <var> <command>...)` before its
`add_test(NAME <test> COMMAND ${<var>})` (two of them inside the registration helpers mg_add_repo_check and
_mg_r6_291_jobs_test). Names, labels, timeouts and pass expressions are unchanged. mg_repo_check's CTest listing
reader (ctestRealCommand) looks through the wrapper, so test-census runner families and test-honesty program keys are
unchanged.
