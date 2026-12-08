# Linux fix briefs for chores C45-C48 (2026-12-07, read-only investigation)

Source findings: [wsl-trial-2026-12-07.md](wsl-trial-2026-12-07.md) (B1-B11, T1-T11). Routing:
[round7-plan.md](round7-plan.md) section 11.3. This note turns each finding into a brief a build-slot agent can start
from without re-investigating. It was written from the code on main 2035bd370, with no build, ctest or Linux run, so
every root cause below is read from the code. Items marked **hypothesis** need a Linux run to confirm.

Rules that hold for every item (CLAUDE.md platform rules):

- Linux x64 is the second platform. Operating-system differences go through the platform seam (`mg_platform`,
  `include/midigenesis/core/platform.h`, `src/platform/platform_{windows,posix}.cpp`), not through new `_WIN32`
  branches in product code. Test programs may keep a local `#ifdef _WIN32` block where the subject of the test is a
  Windows facility (precedent: `tests/qt/test_transcript_dpapi.cpp` with `QSKIP` plus a `tests/windows_only.cmake` entry).
- Windows outputs stay byte-identical. Every fix below says how.
- A test is listed in `tests/windows_only.cmake` only when its subject is a Windows-only facility. A product
  portability defect is fixed, never listed there (MG-992 rule). When the source of a windows_only test program cannot
  compile on Linux, the program is also built only on Windows (`if(WIN32)` around `mg_test_program`, precedent:
  `stress_fixture_tool` in `tests/performance.cmake`) or its body is guarded with `QSKIP`/a printed skip.
- Linux proof: the agents' slots are Windows. Linux evidence comes from `linux-ci` (push to main, or
  `workflow_dispatch` on the group branch if the lead allows it) or from the WSL rerun that section 11.3 schedules after
  these chores land. Every brief names a Windows test that must stay green as well.

## Seams that already exist (use these first)

`include/midigenesis/core/platform.h` (MG-986/987), library `mg_platform`, linked by `mg_core` (PUBLIC), `mg_ledger`
and `mg_job_run`:

| Seam | Windows | POSIX |
|---|---|---|
| `kWindows`, `kPlatformName`, `kExecutableSuffix`, `kTextNewline`, `kCaseInsensitiveFileNames` | true, ".exe", CRLF, true | false, "", LF, false |
| `toTextNewlines` | LF to CRLF | unchanged |
| `getEnv` / `setEnv` / `unsetEnv` | CRT | getenv/setenv |
| `suppressErrorDialogs` / `errorDialogsSuppressed` | SetErrorMode | no-op / true |
| `utcCalendar(time_t)` | gmtime_s | gmtime_r |
| `processCpuTimes()` | GetProcessTimes | getrusage |
| `quoteArgument`, `runShellPipe(cmdline)` | cmd quoting, `_wpopen` with the outer quote pair | `'...'`, popen, `WEXITSTATUS` |
| `runCommand(program, args, {stdinText, captureStderr, workingDirectory})` | built on the two above | same |
| `runOwnedTree` | job object | execvp |

Qt-side seams: `include/midigenesis/qt/credentials.h` (MG-989): `CredentialStore`, `WindowsCredentialStore`,
`SecretServiceCredentialStore` with a mockable `SecretServiceBackend`, `makePlatformCredentialStore()`. Loaders:
`src/qt/projectm_library.cpp` and `src/qt/fluidsynth_loader.cpp` already have a Linux (dlopen) path (MG-990). CMake
host rule: `cmake/host_platform.cmake` (`MG_HOST_WINDOWS`, `MG_HOST_EXE`, `MG_HOST_PRESET_FAMILY`, test input
`MG_SIMULATE_HOST=windows|posix`). Windows-only test registry: `tests/windows_only.cmake` with
`tests/cmake/MidiGenesisWindowsOnly.cmake` (label `windows_only`, property `MG_SKIP_REASON`, DISABLED off Windows,
`<build>/windows_only/registry.tsv`).

New seam functions proposed below (all in `platform.h`, one implementation per platform file; Windows bodies are the
code moved verbatim from the call sites, so Windows behaviour does not change):

| New function | Windows body (moved from) | POSIX body | Used by |
|---|---|---|---|
| `bool isLinkOrReparsePoint(const std::filesystem::file_status&)` | `is_symlink(st) \|\| st.type() == file_type::junction` (src/cli_ws/ws_cli.cpp:798) | `is_symlink(st)` | B5 |
| `[[noreturn]] void terminateNow(int code)` | `TerminateProcess(GetCurrentProcess(), code)` then loop | `std::fflush(nullptr)` is NOT called; `_exit(code)` | B9 (fault children, powerloss child, kill census, task harness, real_validation) |
| `double hostCpuLoad(std::chrono::milliseconds window)` | the `GetSystemTimes` pair over the window (copied from the benches) | two reads of the first line of `/proc/stat`, busy/total | B9 benches |
| `struct ProcessMemory { int64 privateBytes, peakWorkingSet, peakPrivateBytes; std::string source; }; ProcessMemory processMemory()` | `GetProcessMemoryInfo` with `PROCESS_MEMORY_COUNTERS_EX` (PrivateUsage, PeakWorkingSetSize, PeakPagefileUsage) | `/proc/self/status`: `RssAnon` (private), `VmHWM` (peak working set), `VmPeak` (peak commit); source "procfs" | B9 benches |
| `std::string cpuBrand()` | `__cpuid` 0x80000002..4 (copied from frame_budget_bench.cpp) | `<cpuid.h>` `__get_cpuid` on x86-64, else `model name` of `/proc/cpuinfo` | B9 benches |
| `class NamedProcessLock` (`bool acquire(bool wait)`, released in the destructor) | `CreateMutexW(L"Local\\<name>")` + `WaitForSingleObject` (copied from tests/tools/real_validation.cpp:204, :4124) | `open(<temp>/midigenesis-<name>.lock)` + `flock(LOCK_EX[\|LOCK_NB])` | B9 real_validation |
| `std::vector<std::string> otherProcessExeNames()` (lower-case, without this process) | the Toolhelp32 snapshot loop (tests/tools/task_harness/main.cpp:66-75) | `/proc/<pid>/comm` for every numeric entry | B9 task harness |

`mg_platform` links kernel32 only today; `GetProcessMemoryInfo` resolves to `K32GetProcessMemoryInfo` in kernel32 with
the Windows 10 SDK default `PSAPI_VERSION=2`, so no psapi link is added to `mg_platform`. The new functions are not
used by product code, so no product output changes.

---

## C45 (L5a): hosts and seams build

Estimate: **4.5 h** (one group branch). Order: B1 first (it unblocks every repo_check check), then B4, B5, then the
configure warnings.

### C45-1 (B1) py_json.h default argument

- Files: `tools/repo_check/helpers/py_json.h:386-391` (`Value get(std::string_view key, Value def = Value()) const` inside
  `class Value`, whose members have default member initializers).
- Root cause: GCC rejects a default argument that default-constructs the enclosing class inside that class (CWG 1397:
  the class is not complete for its own default member initializers). MSVC accepts it. Every repo_check check includes
  this header, so the whole of `mg_repo_check` fails.
- Fix: two overloads, `Value get(std::string_view key) const { return get(key, Value()); }` and
  `Value get(std::string_view key, Value def) const { ...existing body... }`. The 439 `get("...")` call sites in
  tools/repo_check stay unchanged.
- Windows: same overload resolution and same body; output identical.
- Tests: `governance.r6_repo_check_helpers` (self-test), `governance.r6_repo_check_batch_parity`, the full
  `governance.*`/`docs.*` set on Windows; on Linux every `mg_repo_check` test starts to run.
- Size: 0.3 h.

### C45-2 (B3 guard) raw CR bytes in sources

- Files: the CR bytes themselves are fixed by MG-985 (`src/orchestration/critique_counterfactual.cpp:174`,
  `tests/core_standalone/mgl_theme_follow_check.cpp:45`). New finding: `src/mgl/diagnostic.cpp` has 46 lines ending in
  CR CR LF (lone CR at byte 436, after `namespace {`), so git treats it as binary (`git ls-files --eol`: `i/-text`), as it
  does the two B3 files. GCC compiles it (a lone CR counts as a line end) but line numbers differ from MSVC's.
- Root cause: editors wrote raw CR bytes; nothing checks for them.
- Fix: a rule in mg_repo_check that rejects a CR not followed by LF (and NUL) in tracked `*.cpp`, `*.h`, `*.cmake`,
  `CMakeLists.txt` (from `git ls-files`), with a planted self-test case. Until MG-985 lands, the three files are
  allow-listed with a reason naming MG-985; the existing stale-entry logic of the allowlist removes them when fixed. Put
  it in `tools/repo_check/checks/tooling_portable.cpp` as a new rule `raw-cr` only if its guarded set is widened to src/;
  otherwise a small new subcommand `source-bytes` with its own batch file and parity record (no shared file edited).
  Tell the lead: diagnostic.cpp is mg_core (src/mgl), so its normalisation belongs to MG-985's next_action, beside B3.
- Windows: a check only; no product file changes in C45. (Normalising diagnostic.cpp in MG-985 changes no output:
  the file uses no `__LINE__` or `assert`.)
- Tests: the new check's CTest and its self-test; `governance.r6_repo_check_batch_parity` (new registration recorded).
- Size: 1.0 h.

### C45-3 (B4) `<cmath>` in rhythm_tools.cpp

- Files: `src/mcp/rhythm_tools.cpp:9-14` (includes), `:237` (`std::lround`).
- Root cause: MSVC's `<algorithm>` pulls in `<cmath>`; libstdc++ does not.
- Fix: `#include <cmath>`.
- Windows: no change in generated code.
- Tests: `mcp.*` rhythm tool tests; Linux build of `mg_mcp`.
- Size: 0.1 h.

### C45-4 (B5) junction test behind the seam

- Files: `src/cli_ws/ws_cli.cpp:794-799` (`isLinkOrJunction`, uses `std::filesystem::file_type::junction`, an MSVC
  extension). `midigenesis_ws` never builds on Linux, which is T1 (~130 failures: workspace, studio hosts, governance
  runner/journal, and the follow-on failures noted under C46-4 and C47-10).
- Root cause: MSVC-only enumerator in a Qt-host source.
- Fix: add `mg::platform::isLinkOrReparsePoint(const fs::file_status&)` (table above); `isLinkOrJunction` becomes
  `if (ec) return true; return mg::platform::isLinkOrReparsePoint(st);`. `mg_ws_cli` links `mg_core`, which links
  `mg_platform` PUBLIC, so no CMake change and the MG-332 architecture allow-list is untouched.
- Windows: the Windows body is the moved expression; behaviour identical.
- Tests: add a case to `tests/core_standalone/r7_platform_seam_check.cpp` (a regular directory is not a link; a
  symlink is, where the host allows creating one; on Windows `mklink /J` is not available to the test, so the junction
  case stays covered by the existing workspace scan tests). Windows: `workspace.ws_cli_process`, `cli.r6_*` tests that
  scan roots. Linux: T1's ~130 tests start running.
- Size: 0.75 h.

### C45-5 configure warnings

Each one changes Linux configure output only.

1. **windeployqt on Linux**: `src/cli_ws/CMakeLists.txt:32-63`. Off Windows there is no windeployqt, so the `else()`
   warning fires and `MG_WS_QT_DEPLOY` stays OFF, which makes `cli.r6_ws_starts_without_qt_path`
   (`tests/cli/studio/core/qt_path_test.cmake:6-9`) fail by design. Fix: wrap the windeployqt block in `if(WIN32)`.
   Off Windows, set `MG_WS_QT_DEPLOY` ON with the doc string "build-tree RPATH from Qt's CMake config finds the Qt
   runtime (no deployment step off Windows)", and give `qt_path_test.cmake` a POSIX branch. That branch removes
   `LD_LIBRARY_PATH` entries holding `libQt6Core.so*` instead of PATH entries holding `Qt6Core.dll`, and uses `:` as
   the separator. Windows: the block is unchanged inside `if(WIN32)`. Size 0.6 h.
2. **Qt6::OpenGL / OpenGLWidgets** (`src/gui/CMakeLists.txt:9-13`, `find_package(Qt6 QUIET COMPONENTS OpenGL
   OpenGLWidgets)`): the WSL host lacked the GL development files that `linux-ci` installs (`libgl1-mesa-dev`). Fix:
   add the GL line to the Linux table in `docs/guides/build.md` (section 6). Separately, `cmake/MidiGenesisInstall.cmake:57,
   69,80,87` pass windeployqt-only `DEPLOY_TOOL_OPTIONS` (`--no-opengl-sw --no-system-d3d-compiler --exclude-plugins`)
   to `qt_generate_deploy_app_script`. Pass them under `if(WIN32)` only; off Windows call it without them. If the
   OpenGL warning remains once the GL packages are installed, it comes from these options. Windows: same arguments.
   Size 0.4 h.
3. **Unused CMAKE_C_COMPILER** (`CMakePresets.json:135` linux-gcc, `:158` linux-clang; the project is `LANGUAGES CXX`,
   `CMakeLists.txt:14-17`). Fix: drop `CMAKE_C_COMPILER` from the two Linux presets and change
   `tests/governance/r7/linux_presets_test.cmake:134-138` to require it absent (CXX still `g++`/`clang++`, unpinned).
   Do not touch `windows-msvc` (`:85`): Windows presets stay byte-identical. Size 0.3 h.
4. **`cmake --preset` exits 0 although generation failed** (seen on the first linux-ci run: "No target projectm_stub" at
   generate time, `tests/qt/CMakeLists.txt:362-364` comment). Fix: in `.github/workflows/linux-ci.yml` "Configure",
   fail when the output contains `CMake Generate step failed` or `build/linux-gcc/build-Release.ninja` is missing
   (`set -o pipefail; cmake --preset linux-gcc ... 2>&1 | tee configure.log; ! grep -q "Generate step failed"
   configure.log; test -f build/linux-gcc/build-Release.ninja`). Mention the same check in the build guide.
   Windows CI untouched. Size 0.4 h.
5. **Qt licence files under the aqt layout** (`cmake/MidiGenesisInstall.cmake:27-49`: `${QT6_INSTALL_PREFIX}/../..`
   `/Licenses/LICENSE`, `/Licenses/LICENSE.FDL`, and `share/qt6/wayland/protocols/appmenu/LGPL-2.1-or-later.txt`; the aqt
   and install-qt-action layout has no `Licenses` folder). The ZIP package is Windows-only (`CPACK_PACKAGE_FILE_NAME
   ...-win64`, VC++ runtime). Fix: keep the block unchanged under `if(WIN32)`. Off Windows, print one `STATUS` line
   saying that the packaged licence texts are collected only for the Windows package, instead of three warnings.
   Windows: unchanged. Size 0.3 h.

C45 tests on Windows: full Release ctest (the group touches CMake, so re-run `cmake --preset`), in particular
`governance.r7_linux_presets`, `governance.r6_repo_check_*`, `cli.r6_ws_starts_without_qt_path`, `package.*`.

---

## C46 (L5b): process and runner seams, crashes

Estimate: **6.5 h. Split proposed:** **C46a** (T3, T2 runner, T8: 3.5 h) and **C46b** (T6, T7 diagnosis and fixes:
3-3.5 h, time-boxed, needs a Linux run: WSL or linux-ci with a sanitizer step on the branch).

### C46a-1 (T3) oracle command quoted as one token for sh

- Files: `tests/r6/theory/voice/voice_checkers_check.cpp:138-160` (`runReference`), `tests/r6/theory/v2/v2_checkers_check.cpp:100-120`.
  The same pattern is in `tests/r6/mgl_parity/parity_check.cpp:64-71` (`std::system`) and
  `tests/tools/profile_tool.cpp:408`.
- Root cause: the command is built as `""python" -I "script" check "notes" 2> "err""`. cmd.exe strips the first and
  last quote. sh joins the adjacent quoted and unquoted pieces into one word, so the shell looks for a program named
  `/usr/bin/python3 -I /.../theory_reference.py check ...` and fails. `pclose` on POSIX also returns the raw wait
  status, not the exit code.
- Fix: `mg::platform::runCommand(python, {"-I", script, "check", notes.string(), ...}, {.captureStderr = true})`. This
  drops the temp error file and the `#ifdef _WIN32` `_popen`/`popen` blocks. `runShellPipe` adds the outer quote pair on
  Windows itself and decodes `WEXITSTATUS` on POSIX. For `parity_check.cpp` (stdin from a file, stdout to a file),
  call `runCommand` with `stdinText` set to the file's bytes and write `out` to the file. For `profile_tool.cpp`, the
  same with `selfPath()`.
- Windows: `runShellPipe` builds the same command line (one more outer quote pair, `_wpopen` in binary mode), so the
  child gets identical arguments. Stderr now goes through a temp file named by the seam instead of
  `mg742_oracle_stderr_*.txt`, which is test-internal.
- Tests: `core.r6_theory_voice_checkers`, `core.r6_theory_v2_checkers` (pass pattern `oracle=ran`), the mgl parity
  test of `tests/r6/mgl_parity`, `perf` profile tests on Windows; on Linux the two T3 tests.
- Size: 1.25 h.

### C46a-2 (T2, runner part) fp flag on GCC and the home path in the runner record

- **fp flag.** Files: `src/core/build_provenance.cpp:18-34` (`fpMode()`): only `_MSC_VER` macros map to a mode; off
  MSVC it returns `MG_BUILD_FP_FLAG`, which is "default" (`cmake/MidiGenesisBuildProvenance.cmake:38-43` scans only
  `/fp:` or `-fp:` in `CMAKE_CXX_FLAGS`), so GCC builds report `"fpMode": "unknown"`. The runner then records
  `fp: unknown`, and `tests/r6/runner/test_runner.py:101` requires precise, fast or strict.
  Fix: `cmake/MidiGenesisCompilerFlags.cmake:49-55` (the GCC/Clang branch that adds `-ffp-contract=off`) also adds
  `MG_FP_CONTRACT_OFF=1`. In `fpMode()`, after the three `_MSC_VER` branches, add
  `#elif defined(__GNUC__) && defined(__FAST_MATH__)` returning "fast" and
  `#elif defined(__GNUC__) && defined(MG_FP_CONTRACT_OFF)` returning "precise" (precise means binary64 without
  contraction, the MSVC `/fp:precise` meaning, which is MG-983's determinism criterion).
  Windows: the MSVC branches come first and are unchanged; the definition is added only in the non-MSVC branch.
- **Home path.** Files: `scripts/experiments/run_experiment.py:402-410` (`Context.rel`): an absolute path outside the
  run root stays absolute; `printable_argv` (`:1483-1493`) writes `--dev-bin <path>` with `rel()`. In
  `tests/r6/runner/test_runner.py:80` the dev bin is the build tree. On Windows that tree is under the repository
  (not the home folder), so the home check at `:128-134` passes. In the WSL trial the repository sat under the home
  folder and the path leaked.
  Fix: in `rel()`, an absolute path outside the root that starts with `Path.home()` becomes `~/<rest>` (posix form).
  Windows: runs of record use `--bin-root` inside the root (unchanged); dev runs from a build tree outside the home
  folder are unchanged. **Freeze-sensitive**: it edits `scripts/experiments/run_experiment.py`, whose bytes enter
  `scripts_r6_sha256` (`run_experiment.py:108-116`) of every later manifest. The lead must schedule it before the
  MG-769 candidate SHA (cleanups-before-freeze rule) or drop it and keep the repository outside the home folder on
  Linux (documented in the build guide).
- Tests: `governance.r6_runner` family (`tests/r6/runner/test_runner.py`, `test_bin_root.py`, `test_wrong_build.py`),
  `core.*build_provenance*`, `cli` `--version --json` tests on Windows; Linux: the 13 + 1 T2 failures (with C47-7's
  plant.py fix).
- Size: 1.25 h.

### C46a-3 (T8) backup prune "file in use" on POSIX

- Files: `tests/core_standalone/workspace_backup_schedule_check.cpp:267-293` (`checkRemovalFailureKeepsBackup`);
  product `src/workspace/backup_schedule.cpp:218-231` (rename to `.removing-<name>`, then `remove_all`).
- Root cause: the test makes the rename fail by holding an `std::ifstream` open on the backup database. Windows refuses
  to rename a folder with an open file; POSIX allows it. The rotation succeeds, so `lastFailure` is empty and the
  `ws.backup.prune` check fails. The product behaviour is correct on both platforms.
- Fix (test only): keep the open-file blocker for Windows (`if constexpr (mg::platform::kWindows)`). On POSIX, block the
  rename with `fs::permissions(root, owner_read | owner_exec)` around the second tick and restore `owner_all` after it.
  When the process runs as root (`geteuid() == 0`, permissions are not enforced), print
  `checkRemovalFailureKeepsBackup: skipped (permissions not enforced for root)` and keep the other checks.
- Windows: the Windows branch is the current code.
- Tests: `core.workspace_backup_schedule_standalone` on both.
- Size: 0.75 h.

### C46b-1 (T6) start-up segfaults: core.r6_pin_model, core.r6_album_dup_guard, cli.r6_studio_keys

- **cli.r6_studio_keys (root cause read from the code):** `tests/cli/studio/keys/keys_cli_check.cpp:293`
  (`(*keyOf(list().env["result"], "k1"))["cap_usd"]`) and similar dereferences assume the earlier `keys add`
  succeeded. On Linux `midigenesis_ws` did not build (B5), and once it builds it has no key store off Windows
  (`src/cli_ws/studio_host.cpp:187` `Win32KeyVault` is the only vault; MG-332 forbids linking `mg_qtsupport`, so the
  MG-989 Secret Service store is not reachable; `src/cli/studio_keys.cpp:59-67` answers `studio.host.no_key_store`).
  `keyOf` returns nullptr, and the dereference crashes. `runProc` (`:93-127`) also uses `popen` with raw `pclose`
  status, so exit codes 5 and 7 compare against 1280 and 1792.
  Fix: (a) `EXPECT(k)` before every dereference (no crash on any platform); (b) `runProc` through
  `mg::platform::runCommand`; (c) list `cli.r6_studio_keys` and `cli.r6_studio_keys_redaction` in
  `tests/windows_only.cmake`, reason "midigenesis_ws key store is the Windows Credential Manager (MG-872); off Windows
  the host has no key store (studio.host.no_key_store), MG-989 covers the Linux store". The test's subject is the
  Windows store, whose scratch-credential cleanup (`:131-164`) is Windows-only. Size 0.75 h.
- **core.r6_pin_model, core.r6_album_dup_guard (hypothesis; no Linux run available here):** both programs live in the
  single runner `mg_core_tests` (`tests/cmake/MidiGenesisTestRunners.cmake`). A static-initialisation fault would
  crash every program, so the cause is on their own path. Plausible Linux-only causes, in the order to check:
  1. Container growth policy: libstdc++ grows a `std::vector` by 2x, MSVC by 1.5x, so a pointer or reference into a
     vector across `push_back` dangles at different moments. Candidate: `tests/r6/autonomy/album_duplicates/album_dup_fixture.h:62-112`
     (`copySpan` keeps `like` and `from` pointers into `src.tracks` while `newTrack` pushes into `dst.tracks`; this
     crashes only if a caller passes the same composition as src and dst). Also `newTrack` returns
     `c.tracks.back()`, which is invalidated by the next `newTrack` call if a caller keeps two references.
  2. Unchecked access on an empty container or a missing JSON member whose MSVC Release behaviour happens to be benign
     (`front()`, `[0]`, `asArray()[i]`), reached because an earlier Linux-only difference (CRLF in a fixture read, a
     path separator, case of a file name) changed the data. The pin-model fixtures (`tests/r6/pin_model/*.json`) are
     LF text; the check reads them in binary mode.
  3. Uninitialised scalars in aggregates initialised with `{}` versus default construction. The structs read here
     (`ModelsPageResponse`, `ProviderFailure` in `include/midigenesis/ai/provider.h:114-121`) all have initialisers, so
     this is less likely for pin_model.
  4. ODR clash inside the runner: two test programs that define a class of the same name outside an anonymous
     namespace with different inline members. A scan of tests/ for top-level struct/class names found only
     namespaced duplicates (`StepClock` in `mgtest` and `r6pb`, `Ids` in `budget_link` and `resume_routing`). Confirm
     with `-flto -Wodr`.
  Diagnosis recipe for the agent (WSL, Linux build only, never on the gate tree): configure a scratch `linux-gcc` tree
  with `-DCMAKE_CXX_FLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -D_GLIBCXX_ASSERTIONS"`, build
  `mg_core_tests`, run `mg_core_tests r6_pin_model_check tests/r6/pin_model` and
  `mg_core_tests album_dup_guard_check tests/fixtures`, and read the first sanitizer report. If no WSL time is
  available, add a temporary `workflow_dispatch` job to linux-ci on the branch that runs the same two programs under
  ASan and uploads the log; remove it before merge. Fix whatever the report names, with a Windows-neutral change
  (index checks, `reserve`, or holding indices instead of pointers). Size 1.5-2 h, time-boxed at 2 h; if not resolved,
  park only these two tests with the sanitizer log in the chore notes (no windows_only listing: they are not
  Windows facilities).

### C46b-2 (T7) core.run_policy `std::bad_alloc` in "apply rules"

- Files: `tests/core_standalone/run_policy_check.cpp:92-160` (`applyRules`), product
  `src/orchestration/run_policy.cpp`, header `include/midigenesis/orchestration/run_policy.h:31-72`, fixture
  `tests/core_standalone/session_mode_fixture.h`.
- **Hypothesis**: `bad_alloc` is almost always a garbage size: a `reserve`/`resize`/`std::string(n, c)` with an
  unsigned value that underflowed, or a length read from uninitialised or dangling memory. Candidates to inspect under
  ASan: `World::eventCount()` (`:60`, `events(100000)` on a temporary store handle), `stageMilestones(plan)` copies,
  and the JSON (de)serialisation of `PolicyVersion` (`ws::UtcTime at;`, `:65`, check that `UtcTime` default-initialises
  its value). Use the same sanitizer recipe as C46b-1 with `mg_core_tests run_policy_check`.
- Windows: fixes are index/initialisation corrections, so Windows output stays identical (run
  `core.run_policy`, `core.session_*`, `orchestration` tests).
- Size: 1 h, inside the C46b time box.

---

## C47 (L5c): test portability

Estimate: **12.5 h. Split proposed into three groups:**
**C47a** B9 (seam functions plus the 16 sources: 5 h), **C47b** B6, B7, B8, B10, B11, T2 plant.py, T9 (3.5 h),
**C47c** T10 and T11 (4 h). C47a adds to `platform.h`, so it goes first or runs alone in that file. C47b and C47c touch
disjoint files.

### C47b-1 (B6) fake_fluidsynth export macro and fopen_s

- Files: `tests/tools/fake_fluidsynth.cpp:13` (`#define MGFAKE_API extern "C" __declspec(dllexport)`), `:50`
  (`fopen_s`); built in `tests/fluidsynth/CMakeLists.txt:13-17` on every platform with Qt.
- Fix: `#if defined(_MSC_VER)` `__declspec(dllexport)` `#else` `__attribute__((visibility("default")))` in a small
  `tests/support/mg_test_export.h` (MG_TEST_EXPORT), used by this file and `tests/qt/stubs/projectm_stub.cpp` if that
  stub is ever built off Windows. Replace `fopen_s` with `std::fopen`; the target has `_CRT_SECURE_NO_WARNINGS` through
  `mg_apply_flags`, so MSVC raises no C4996.
- Windows: the same export and the same read.
- Tests: `test_fluidsynth_loader`, `test_instrument_preview`, the `fluidsynth_tool` selftest. On Linux the loader's
  dlopen path (MG-990) now gets a real `.so` stand-in.
- Size: 0.4 h.

### C47b-2 (B7) adversarial_worker

- Files: `tests/tools/adversarial_worker.cpp` (82 lines: winsock2, `VirtualAlloc`, `CreateFileA`, `CreateProcessA`,
  `#pragma comment(lib, "ws2_32.lib")`); registered in `tests/qt/CMakeLists.txt:28-29`; its only user is
  `tests/qt/test_sandbox.cpp` (MG-096 AppContainer sandbox, `src/qt/sandbox.cpp`, Windows only).
- Decision: **windows_only**. The worker probes escapes from the AppContainer sandbox, and the sandbox exists only on
  Windows.
- Fix: wrap `mg_test_program(mg_core_tests adversarial_worker ...)` in `if(WIN32)`. Add `test_sandbox` to
  `tests/windows_only.cmake` with the reason "Windows AppContainer sandbox and job-object limits (MG-096) probed by the
  adversarial worker". Guard the body of `test_sandbox.cpp` with `#ifndef _WIN32 QSKIP(...)`, as transcript_dpapi
  does, if it does not compile off Windows.
- Windows: unchanged registration.
- Tests: `governance.r7_windows_only_labels` (new entry), `test_sandbox` on Windows.
- Size: 0.4 h.

### C47b-3 (B8) gmtime_s in regression_tool

- Files: `tests/tools/regression_tool.cpp:498-505` (`today()`).
- Fix: `const std::tm tm = mg::platform::utcCalendar(std::time(nullptr));`.
- Windows: `utcCalendar` is `gmtime_s` on Windows.
- Tests: the regression tool tests (`regression.*`).
- Size: 0.15 h.

### C47a (B9) windows.h in test tools, decided per tool

| Tool (file) | What it does with Windows APIs | Decision | Change |
|---|---|---|---|
| `tests/cli/studio/script/kill_census.cpp` (cli.r6_studio_script_kill_census) | children by `CreateProcessW` with pipes (`:120-160`), self-kill `TerminateProcess` (`:59-63`) | **port** (atomicity under kill is a product property) | children through `mg::platform::runCommand(selfExe, {"child", ...})` (the child kills itself, so a synchronous run is enough; exit code `kKilledExit` arrives through `WEXITSTATUS`); `killSelf` becomes `mg::platform::terminateNow(kKilledExit)`; self path from `QCoreApplication::applicationFilePath()` (the program is in mg_qt_tests). The report header text stays as is |
| `tests/fault/fault_child_support.h` (MG-558..562 fault children) | `TerminateProcess(GetCurrentProcess(), 9)` | **port** | `killSelf()` calls `mg::platform::terminateNow(9)`; remove the windows.h include |
| `tests/tools/workspace_powerloss_child.cpp` | `TerminateProcess` on itself, exit 9 (`:93`) | **port** | `terminateNow(9)` |
| `tests/tools/bench_tool.cpp` (catalog) | `GetProcessMemoryInfo` (`:42`) | **port** | `processMemory()` |
| `tests/tools/frame_budget_bench.cpp`, `interaction_latency_bench.cpp`, `startup_resume_bench.cpp` | `GetSystemTimes` host load (`:94-96`, `:94-96`, `:85-87`), `__cpuid` brand | **port** the helpers; the budgets stay Windows records | `hostCpuLoad(1s)`, `cpuBrand()`. The smoke tests (`perf.*_smoke`) only check the report schema (`tools/repo_check/checks/frame_budget.cpp`, `interaction_latency.cpp`, `startup_resume.cpp`: cpu, os, compiler, qt strings), so they run on Linux. The budget records and `perf_gate.cmake` stay Windows measurements (owner device) |
| `tests/tools/memory_budget_bench.cpp` | `PrivateUsage`, `PeakWorkingSetSize`, `GetSystemTimes`, `__cpuid` | **port** | `processMemory()`, `hostCpuLoad`, `cpuBrand`; on Linux `private_bytes` is RssAnon (documented in the report's `os`/source field); the schema check (`memory_budget.cpp:127-171`) holds on both |
| `tests/tools/studio_baseline.cpp`, `workspace_scale_bench.cpp` | the same three helpers | **port** | same; drop `psapi` from `tests/performance.cmake:47,86,112` or wrap it in `if(WIN32)` (precedent `tests/regression/CMakeLists.txt:39-41`) |
| `tests/tools/task_harness/main.cpp` (usability.task_success_smoke, counts-only) | host load, Toolhelp32 census of other bench processes (`:60-75`, exit 4 for timed runs), timeout self-kill (`:230`), vectored exception handler with `CaptureStackBackTrace` (`:139-156`, diagnostics only) | **port** | `hostCpuLoad`, `otherProcessExeNames()` (`.exe` names compared after stripping `kExecutableSuffix`), `terminateNow(5)`; the exception-handler block stays as a Windows-only diagnostic inside `#ifdef _WIN32` (test tool, no output change) |
| `tests/tools/real_validation.cpp` (library `mg_real_validation`, used by the mock tests `test_real_song_production`, `qt.real_song_resume_commits_once`) | named mutexes `Local\\MidiGenesisRealSpendLedger` (`:204`) and `...RealKeyRingRun` (`:4124`), crash injection `TerminateProcess(...,99)` (`:1025`) | **port** (the mock tests are portable) | `NamedProcessLock`, `terminateNow(99)`. `test_real_validation_connect` uses the real Windows Credential Manager (`tests/qt/CMakeLists.txt:168-169`): **windows_only**, reason "real Windows Credential Manager target (MG-494 connect); MG-989 tests cover the Linux store" |
| `tests/workspace_qt/test_fault_disk_access.cpp` (MG-563) | deny ACEs with `SetNamedSecurityInfoW`/`SetEntriesInAclW` for the REAL permission fault (`:37` onward); the injection matrix, the quota and the locked cases are portable | **port** with a POSIX permission branch | ACL helpers inside `#ifdef _WIN32`; POSIX: `chmod 0444` on the file and `0555` on the folder, restored afterwards; skip only the permission case when `geteuid() == 0`. `advapi32` (`tests/fault_storage.cmake:19`) under `if(WIN32)` |
| `tests/qt/test_credentials.cpp` (MG-169) | `CredWriteW` for a malformed stored value (`:243`); validation, redaction, dev-override and mock-server cases are portable | **port**, Windows store cases guarded | the store round-trip and malformed-value slots use `makePlatformCredentialStore()`. On Linux they run against an in-test `SecretServiceBackend` mock through `SecretServiceCredentialStore`; the `CredWriteW` planting stays under `#ifdef _WIN32` with `QSKIP` otherwise. Not listed as windows_only (most of the test runs) |
| `tests/qt/test_credentials_multikey.cpp` (MG-871) | enumerates Windows Credential Manager entries by prefix (`:24-35`) | **windows_only** (its subject is the Windows store layout) | body under `#ifdef _WIN32`, `QSKIP` otherwise; reason "one Windows Credential Manager entry per key label (MG-871); the Linux Secret Service store is covered by test_r7_credential_store" |
| `tests/qt/test_projectm_loader.cpp` (MG-296) | `GetModuleHandleW`/`GetProcAddress`; PE image and `.dll` cases; the stub libraries are built only `if(WIN32)` (`tests/qt/CMakeLists.txt:347-358`) | **windows_only** for this file (the Linux loader has its own MG-990 tests) | body under `#ifdef _WIN32` with `QSKIP`; registry entry, reason "Windows PE loader checks (LoadLibraryExW, .dll names, PE image validation) of the projectM loader; the Linux ELF/dlopen path is covered by MG-990 tests" |

Windows: every Windows body is moved verbatim into `platform_windows.cpp` or stays inside the test's `#ifdef _WIN32`.
The bench reports are measurements, not pinned outputs; their field names do not change. C47a tests: the new seam
cases in `tests/core_standalone/r7_platform_seam_check.cpp` (terminateNow in a child returns the code; hostCpuLoad in
[0,1]; processMemory > 0 with a known source; NamedProcessLock excludes a second holder), plus every perf smoke,
`usability.task_success_smoke`, the fault and powerloss tests, `cli.r6_studio_script_kill_census`,
`governance.r7_windows_only_labels` on Windows. On Linux, `mg_qt_tests` (296 tests) and `mg_studio_tests` (206) build.
Size: 5 h (2 h seam and seam tests, 2.5 h for 16 files, 0.5 h CMake and registry).

### C47b-4 (B10) `acct` collides with POSIX `acct()`

- Files: `tests/qt/test_cloud_regression.cpp:46` and 10 more uses (`:123`, `:220-223`, ...).
- Fix: rename to `fixtureAccount` (inside the file's anonymous namespace).
- Windows: same strings.
- Tests: `test_cloud_regression`.
- Size: 0.1 h.

### C47b-5 (B11) brace-init assigned to a conditional lvalue

- Files: `tests/qt/test_provider_integration_gate.cpp:749` and `:763`
  (`(claude ? pipe2.claudeScript : pipe2.qwenScript) = {toolUse(...), endTurn("x")};`).
- Fix: `= decltype(pipe2.claudeScript){toolUse(...), endTurn("x")};` (same for pipe3).
- Windows: identical semantics.
- Tests: `test_provider_integration_gate`.
- Size: 0.2 h.

### C47b-6 (T2, plant part) plant.py drops the executable bit

- Files: `tests/r6/runner/plant.py:86` (`shutil.copyfile(src, rel / exe_name(name))`); also check `:75-79`
  (analysis scripts, not executed directly).
- Fix: `shutil.copy(src, dst)` (content plus mode bits). On Windows the content is the same and the mode copy is a
  no-op.
- Tests: the T2 runner tests and `governance.r6_null_wording` (`tests/r6/stats/test_null_wording.py` imports `plant`
  and runs a planted dry run), which the trial listed under T10.
- Size: 0.2 h.

### C47b-7 (T9) ledger fixtures with Windows separators and console encoding

- Files: harness `tests/ledger_cpp/ledger_cases.cmake` (stdout normalisation `:242-252`, ledger change `:137-168`, the
  platform-newline copy `:222-225`); fixtures under `tests/ledger_cpp/expected/`; tests in `tests/ledger_cpp/CMakeLists.txt:27-75`.
- Inspection result:
  - CRLF is already handled: stdout is normalised `\r\n` to `\n` (`:244`), the ledger diff strips `\r` (`:150`), and
    the platform-newline copy is made only on a Windows host (`:222`). The two CRLF fixture manifests
    (`tests/ledger_cpp/fixtures/gate-manifest-MG-137.json`, `-MG-828.json`, `-text`) are the same bytes on every
    checkout.
  - Backslash separators recorded in 7 expected files: `expected/bind/ledger_hit.txt:3`, `nonascii_name.txt:3`,
    `plan_fallback_emdash.txt:4`, `plan_fallback_hyphen.txt:4` (`@ROOT@\\specs\\...` in the bind JSON, from
    `tools/ledger/bind.cpp:44` and `reports.cpp:444` `nativeRel`); `expected/extend/11-r4-check-manifest-drift.txt:4`,
    `29-r5-check-manifest-drift.txt:4` (`@CASE@\bad-manifest.json`); `expected/record/13-extend-write-manifest.txt:5`
    (`@SIDE@\ledger-append.json`). mg_ledger prints native paths on purpose (Python parity).
  - Console encoding: `tools/ledger/text.cpp:184-215` encodes stdout as cp1252 on Windows and refuses characters
    outside it, as Python did. On Linux it writes UTF-8. Cases whose stdout echoes non-ASCII record text (for example
    `cases/reports/04-notes.cmake`, and the validator and wording messages that quote notes) produce different bytes.
  - Input written with Windows separators: `cases/reports/02-real-validation.cmake:2`
    (`.autonomy\\evidence\\MG-704\\x.json`). On POSIX this is one file name, so path resolution and the report differ.
  - `record/13` also fingerprints a `COMPARE_FILES` output written with platform newlines (the only case with
    COMPARE_FILES).
- Fix (keeps every Windows fixture byte-identical): the harness looks for `EXPECTED/<set>/<case>.posix.txt` off
  Windows and uses it when present, otherwise the shared fixture. Record the POSIX variants on Linux
  (`-DRECORD=ON -DRECORD_SUFFIX=.posix` off Windows only) for exactly the cases that differ, and list each one with its
  cause (separator, console encoding, Windows-style input path, newline of a compared output) in
  `tests/ledger_cpp/fixture-changes.md`. Also normalise `\r\n` before the `COMPARE_FILES` SHA-256. That changes the
  Windows fingerprint of record/13, so instead record that one case's hash over LF-normalised bytes on both
  platforms, re-recorded on Windows once and listed in fixture-changes.md. No mg_ledger change.
- How to find the full list: run the seven T9 tests once on Linux with `-DREPORT=...` (the harness writes the
  fingerprint differences per case) and record variants only for those cases.
- Tests: `governance.r6_ledger_cpp_{validate,record,set,lint}_diff`, `governance.r6_mg_ledger_commands`,
  `governance.ledger_validator`, `ledger_wording`, `round2_audit`, `ledger_extend_negative`,
  `ledger_extend_round5_negative`, `ledger_extend_round6`, `round6_amend_sequence`, `governance.r6_ledger_cpp_bind_diff`
  on Windows (unchanged) and Linux.
- Size: 2 h (needs one Linux run to record the variants; without it the harness change still lands with the 7 known
  separator cases recorded by hand).

### C47c-1 (T10) Windows-shaped repository checks, test by test

| Test | Windows assumption (file:line) | Portable form | Size |
|---|---|---|---|
| `build.compiler_cache` | stub program written with `file(WRITE)` (`tests/cmake/compiler_cache_test.cmake:22-23`); POSIX `find_program` (`cmake/MidiGenesisCompilerCache.cmake:66`) skips files without the execute bit, so every "stub-present" scenario sees `absent` | `file(CHMOD "${stub_dir}/${stub_name}" FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)` after writing (CMake 3.19+); no-op meaning on Windows | 0.2 h |
| `build.sccache_optin` | same stub (`tests/cmake/sccache_optin_test.cmake:20-21`) | same CHMOD | 0.1 h |
| `governance.r6_gate_redact_home` | the redactor accepts only drive-letter homes (`cmake/gate.cmake:246-247`, `^[A-Za-z]:/.+/.+`); the test plants `C:\Fake\Home` with `HOME=` empty (`tests/governance/r6/gate_workflow/redact_home_test.cmake:6-12`). On Linux the real `HOME=/home/<user>` is never redacted from gate logs | `_gate_redact_home` also accepts a POSIX home (`^/.+/.+`, forward form only) and replaces it with `%USERPROFILE%`, keeping one marker so recorded Windows logs are unchanged; the test gains a POSIX case (`HOME=/fake/home/u`) and keeps the Windows case | 0.5 h |
| `governance.r6_install_without_python` | the planted package is the Windows ZIP layout (`tests/repo_check/r6-281/package-files.txt`: DLLs, `.exe`, VC++ runtime), PATH built from `SystemRoot`/System32 with `;` (`tests/repo_check/drivers/r6-281-install-without-python.cmake:32-51`), launch checks expect `midigenesis_visualhost.exe` (`:164`) | **windows_only**: the subject is the Windows package (ZIP, `-win64`, VC++ runtime); reason "Windows ZIP package install check (DLL layout, VC++ runtime, .exe launch paths)" | 0.2 h |
| `governance.r6_test_lists_per_area` | the snapshot `tests/r6/process/test-names-before-split.txt` was taken on windows-msvc; names registered only on Windows (`if(WIN32)` blocks: projectm stub tests, `stress_fixture_tool`, `governance.r6_ledger_cpp_bind_start_failure`, `release.offline_pre_acceptance`, ...) are missing on Linux (`tests/r6/process/test_test_lists_per_area.py:84-94`) | the checker also reads `<build>/windows_only/registry.tsv` and, off Windows, does not count names whose `present` column is 0. Every Windows-only `add_test` inside `if(WIN32)` gets a `tests/windows_only.cmake` entry so it appears in the registry (present 0 on Linux) | 0.5 h |
| `governance.r6_repo_check_batch_parity` | `release.offline_pre_acceptance` is registered only `if(... AND WIN32)` (`tests/repo_check/batches/r6-282.cmake:33-40`), so batch-parity reports it as a lost test name (`tools/repo_check/checks/batch_parity.cpp:131`) | register it on every platform and list it windows_only (reason "Windows connection-table observer of the launched studio before AI acceptance (MG-585)"), so it is disabled off Windows and still registered; or give batch-parity `--windows-only <registry.tsv>` with the same present-0 rule. Prefer the first (no checker change) | 0.3 h |
| `governance.r6_test_honesty` | program keys keep the `.exe` suffix: reasons in `tests/r6/end_user_paths/honesty-reasons.json` list `mg_core_tests.exe`, `mg_ledger.exe`, `midigenesis.exe`, ...; `programKey` (`tools/repo_check/checks/test_honesty.cpp:37-50`) takes the base name as is, so on Linux every runner test "has no reason" and every `.exe` entry is stale | `programKey` and the reason loader both strip a trailing `.exe` (case-insensitive) before comparing; the JSON file stays as is, so Windows verdicts and the file bytes do not change | 0.4 h |
| `governance.r6_musicxml_xsd_skip_reason` (the "musicxml skip text" item) | the skip path ends with `cmake_language(EXIT 77)` (`tests/cmake/musicxml_xsd_test.cmake:9`, `mcp_musicxml_xsd_test.cmake:9`), which CMake 3.28 rejects, so the skip exits 1 instead of 77; libxml2 was also missing on WSL. The reason text asks for "an MSVC build of libxml2" (`tools/musicxml_xsd/CMakeLists.txt:8`) | fixed by C48-1 (CMake >= 3.29 on Linux). Optional: off MSVC, word the reason "install the libxml2 development package (for example libxml2-dev)"; Windows text unchanged. Add `libxml2-dev` to the linux-ci apt line so the validator is built and the schema tests run instead of skipping | 0.3 h |
| `governance.r6_gate_workflow_manifest_equal` (the "gate manifest" item) | case (2) expects the windows-msvc step commands (`tests/r6/gate_workflow/manifest_equal_test.cmake:73-86`, regex `windows-msvc-release -j 8.*windows-msvc-core-release -j 8`), while gate.cmake on a Linux host uses `MG_HOST_PRESET_FAMILY` linux-gcc; the scratch copy has no `host_platform.cmake` (`:58`); case (3) expects exit code 7 through `_gate_exit` (`cmake/gate.cmake:67-75`), which falls back to exit 1 below 3.29 | copy `cmake/host_platform.cmake` into the scratch repo and run cases (1) and (2) with `-DMG_SIMULATE_HOST=windows` (the subject is equality with the recorded run-gates.ps1 manifest); case (3) is fixed by C48-1 | 0.4 h |
| `docs.check` | needs `midigenesis_ws` (B5, `tests/repo_check/batches/r6-277.cmake:33-41`); `ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH}"` joins with `;` | follow-on of B5 (C45-4); re-check after C45. See the PATH row below | 0 h (verify) |
| `governance.r6_studio_action_audit` | needs `midigenesis_ws` (`tests/cli/CMakeLists.txt:794`) | follow-on of B5; re-check after C45 | 0 h (verify) |
| `governance.round5_journey_record_hygiene` | the hygiene check flags `/home/` paths (`tools/repo_check/checks/journey_hygiene.cpp:71-87`), and the process journey needs `--ws` (B5) | follow-on of B5. If a regenerated record still holds a `/home/...` path after C45, the record writer leaks a POSIX build path (on Windows a drive path would be flagged the same way, so it does not leak there): fix that writer. Re-check after C45 | 0.3 h (verify, and fix if needed) |
| `governance.r6_validity_cards_cite_results` | needs `midigenesis_ws` (`tests/governance/CMakeLists.txt:534-539`) | follow-on of B5; re-check | 0 h (verify) |
| `governance.r6_null_wording` | uses `tests/r6/runner/plant.py` (T2 executable bit, runner fp flag) | fixed by C47b-6 and C46a-2 | 0 h (verify) |
| PATH separator in 132 test registrations (40 files) | `ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};..."` writes a `;`-joined PATH, baked at configure time. On Linux the first entry of the original PATH is lost (merged with the Qt folder). The runner-level `ENVIRONMENT_MODIFICATION PATH=path_list_prepend:...` (`tests/cmake/MidiGenesisTestRunners.cmake:162-166`) already adds the Qt folder portably | define `MG_TEST_PATH_SEP` (`\;` on Windows, `:` elsewhere) next to `MG_QT_BIN_DIR` and replace the literal `\;` after `${MG_QT_BIN_DIR}` mechanically. Windows: the same string is generated | 0.5 h |

### C47c-2 (T11) windows_only tests without a visible reason on Linux

- Files: `tests/cmake/MidiGenesisWindowsOnly.cmake:36-46` (sets LABELS, `MG_SKIP_REASON`, DISABLED),
  `tests/governance/r7/windows_only_labels_test.cmake`, `tools/repo_check/checks/windows_only_labels.cpp:35-56,84-98`.
- Root cause (**hypothesis**): the check reads `MG_SKIP_REASON` from `ctest --show-only=json-v1`. The Windows runs
  pass, so the property is listed there. On the WSL host (CMake 3.28.3) the reason is missing for disabled tests: the
  JSON property dump differs by CMake version (custom properties and DISABLED tests). CTest's "Not Run (Disabled)" line
  can never show a custom reason, which is why linux-ci prints `registry.tsv` in a separate step.
- Fix: first re-check after C48-1 (CMake >= 3.29 on Linux). If it still fails, make the check take the reason from
  `registry.tsv` (written by the same `mg_windows_only_tests` call) when the JSON lacks it off Windows. On Windows the
  JSON path stays the only source, so the verdicts are unchanged.
- Tests: `governance.r7_windows_only_labels` (with the new C47 registry entries) on both.
- Size: 0.5 h.

---

## C48 (L5d): CI and determinism

Estimate: **4.5 h** (T4 1.5 h, T5 3 h). C48 starts after `chore/c42-c30-crt-parity` merges (that branch carries the
C42 CRT parity rule in `scripts/experiments/evidence.py`, `freeze.py`, `tests/r6/stats/test_multiplicity.py`) and
reuses its comparator, so the rule exists once.

### C48-1 (T4) CMake 3.29 features

Every script that needs 3.29:

| Script | 3.29 use | On 3.28 |
|---|---|---|
| `cmake/build_token.cmake` | `cmake_minimum_required(VERSION 3.29)` (`:45`); `cmake_language(EXIT 4/2/3/1/${_rc})` (`:80,153,157,217,219`) | refuses to run |
| `cmake/msvc_env.cmake` | minimum 3.29 (`:27`); EXIT (`:86,95,107,137,139`) | refuses to run |
| `cmake/release_regression.cmake` | minimum 3.29 (`:24`); EXIT (`:32,38,46,68,91,402`) | refuses to run |
| `tests/cmake/musicxml_xsd_test.cmake:9`, `tests/cmake/mcp_musicxml_xsd_test.cmake:9` | unguarded `EXIT 77` (skip code) | error, exit 1 |
| `tests/governance/build_token_test.cmake:76` | unguarded EXIT | error |
| `tests/repo_check/r6-268/ux_inventory_driver.cmake:33,56`, `tests/repo_check/r6-271/screenshot_driver.cmake:59,67,77,122` | unguarded EXIT | error |
| `cmake/agent_slot.cmake:51`, `check_package.cmake:21`, `gate.cmake:72`, `goldens_update.cmake:43`, `lab_bin_drop.cmake:23`, `owner/owner_common.cmake:43`, `perf_runner_common.cmake:23`, `repin_cause.cmake:18`, `tests/r6/agent_slot/slot_refusals_test.cmake:159`, `tests/repo_check/drivers/r6-288-perf-runners.cmake:447` | guarded by `if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)` with a `FATAL_ERROR` fallback | runs, but every non-zero code becomes 1 |

- Root cause: Ubuntu 24.04's apt CMake is 3.28.3; `cmake_language(EXIT)` arrived in 3.29.
- A 3.28-compatible replacement does not exist for codes other than 1. In script mode, `message(FATAL_ERROR)` is the
  only other way to set a non-zero exit, and it always gives 1. The build token's try mode (2), the musicxml skip (77)
  and the gate's step codes (7 in the manifest test) depend on the real code. Replacing them would change Windows
  behaviour.
- Proposed fix: **require CMake >= 3.29 on Linux**, without downloading anything in the build:
  1. `.github/workflows/linux-ci.yml`: the job already uses the runner image's CMake ("GCC and CMake come with the
     runner image"); GitHub's ubuntu-24.04 image ships a current CMake (3.31.x at the time of writing), not Ubuntu's
     3.28. Add a step right after "Install build tools" that fails with a clear message when
     `cmake --version` is below 3.29 (`cmake -P` one-liner comparing `CMAKE_VERSION`). Nothing is installed or
     downloaded by the build or the workflow for CMake.
  2. `CMakeLists.txt` after `project()`: `if(NOT WIN32 AND CMAKE_VERSION VERSION_LESS 3.29) message(FATAL_ERROR "Linux
     builds need CMake 3.29 or newer (the agent, gate and test scripts use cmake_language(EXIT)); Ubuntu 24.04's apt
     CMake is 3.28: install a newer CMake (Kitware APT repository or the official release) yourself")`. Windows is
     excluded, so its minimum stays 3.25 and nothing changes there.
  3. `docs/guides/build.md` section 6, Linux table: CMake "3.29 or newer" with the same hint.
  4. The 9 unguarded call sites need no change once 3.29 is guaranteed. The guarded fallbacks stay for Windows hosts
     with an older CMake.
- Windows: no file read on Windows changes behaviour (the configure check is `NOT WIN32`).
- Tests: `governance.r7_linux_presets` (if it checks the minimum), `governance.build_token`, `governance.r6_gate_*`,
  `governance.r6_musicxml_xsd_skip_reason`, `export.musicxml_xsd`, the r6-268 and r6-271 drivers; on Linux the ~20 T4
  failures.
- Size: 1.5 h.

### C48-2 (T5) Linux float pins under reproduction-rules 2a and C42

Rule (docs/lab/paper/v2/reproduction-rules.md section 2a): on the machine of record (Windows, dynamic CRT, pinned
`ucrtbase`), bit-exact against the pins. On any other machine: `erfc`, `exp`, `log`, `lgamma` (and `sin`, `cos`,
`sqrt` where gauss uses them) within 4 ULP of the pins, derived values within 1e-12 relative, every derived decision
identical, and the C++ module bit-equal to live Python on the same machine.

| Test | Where it compares | Fix |
|---|---|---|
| `core.metric_baseline` (1 ulp) | `tests/tools/metric_tool.cpp:467-472` compares `baselineSnapshot` (`src/analysis/metric_registry.cpp:386-393`, `fmt17` values) line by line with `tests/fixtures/metrics/baseline_v1.txt` | find the metric on Linux (the diff line names fixture and id). If it comes from libm (log/exp/pow in an entropy or fit), compare off the primary platform at the Track B class tolerance (1e-9 ratios, 1e-7 log/exp) with `unknown` flags and every other field exact, through a test-side `diffSnapshotsWithin`. Windows keeps exact line equality. If it comes from summation order or a tie, fix the order in the product (MG-985 determinism criterion, Windows-identical) instead |
| `core.r7_stats_python_rng` (gauss) | `tests/r6/stats/r7/r7_stats_check.cpp:150-196` compares `pyRepr(r.gauss(0,1))` strings exactly with `tests/r6/stats/r7/pins/rng.json` | keep `random`, `getrandbits32`, `randbelow1000` exact (integer and dyadic). For `gauss`, off `kPrimaryPlatform` (`:75-79`) parse the pin and compare within 4 ULP, counting library differences in the OK line, as `portableMath` does |
| `core.r7_stats_portable_math` (not failing yet, same rule) | `:113-118` off the primary platform uses an absolute 1e-7 tolerance | tighten to 4 ULP to match rule 2a (the rule says the 1e-7 log/exp tolerance "says nothing about very small erfc values") |
| `governance.r6_stats_parity` | `tests/r6/runner/test_stats_parity.py`: C++ vs stats.py at 1e-12 (`:25-33`), plus "pins under tests/r6/stats/r7/pins must still equal stats.py (make_pins.py check mode)" | on the same machine C++ and Python stay compared bit for bit (both reach the same libm). The pins check moves to the 2a rule off the pinned runtime (exact on Windows with the pinned `ucrtbase`, 4 ULP and 1e-12 elsewhere), using the comparator from chore C42 |
| `governance.r6_stats_power` | `tests/r6/stats/test_power.py:46` regenerates `power_reference.json` from stats.py and compares the text byte for byte | off the machine of record, compare the regenerated JSON value by value (2a tolerances, decisions such as critical values exact) instead of as text; Windows keeps the byte comparison |
| `governance.r6_stats_reference_values` | `tests/r6/stats/test_validation.py --part reference` against `tests/r6/stats/reference/*.json` (written on Windows by `stats_reference.py`) | same value-wise comparison off the machine of record, with each case's own `tolerance` where present and decisions exact |

- Windows: every primary-platform branch keeps its exact comparison. The `--evidence` self-test files under
  `.autonomy/evidence/MG-705`, `MG-721` are written by these tests; check that the Linux branch writes the same
  schema and that no committed evidence file is rewritten by a Windows run.
- Tests: the five above, `core.r7_stats_*`, and `core.r7_note_identity` on linux-ci (decisions identical).
- Size: 3 h.

---

## SHA-pinned text fixtures without a line-ending attribute

Method: every tracked file whose index copy is LF text with no `-text`/`eol` attribute was hashed as LF and as CRLF
bytes, and both hashes were searched for in every tracked file (`git ls-files`; nothing under out/ was read).

- **Pinned by their CRLF hash (break in an LF checkout), test-exposed: 6 MGL fixtures.**
  `tests/fixtures/mgl/register_planner/layered.mgl` (pins-manifest, `tests/fixtures/r7/lab/real/outputs.json`;
  cli.r7_lab_control), `arrangement/five_minute.mgl`, `compile/reference.mgl`, `format/extended.canonical.mgl`,
  `harmony/mixed_meter.mgl`, `harmony/pickup_compound.mgl` (pins-manifest, `tests/fixtures/r7/plan/expected/oracle.json`,
  `plan/real/outputs.json`). These are exactly the six that the unmerged branch `chore/c42-c30-crt-parity` (commit
  1fd7d5a21) gives `text eol=crlf`. Nothing more is needed once that branch merges.
- **Pinned by their CRLF hash, provenance only (no test recomputes them):**
  - 7 experiment scripts recorded in R7 oracle `generated_by` fields and therefore in pins-manifest `values`:
    `scripts/experiments/smf.py` (`tests/fixtures/r7/form_score/oracle.json:390` `smf_py_sha256`, `seam_table/oracle.json`),
    `corpus.py`, `e56/analysis.py`, `e57/analysis.py`, `e63/analysis.py` (`lab_attributes/oracle.json`),
    `e02/analysis.py` (`form_score`), `e29/analysis.py` (`auto_trace`). The runner's own script hash normalises CRLF
    (`run_experiment.py:108-116`, `sha256_lf`). These records describe the Windows checkout. If a later check ever
    compares them with the live scripts, it must hash LF bytes; flag this to the MG-965 equivalence-removal owner.
  - 33 paper literature files (`docs/lab/paper/evidence/literature/review-*.json`) and `docs/lab/paper/tools/integrate.py` in
    `docs/lab/engineering/rounds/round6/evidence-release/citation-integrity.json` `inputs`; and
    `docs/lab/engineering/protocol/prompts/tuning.json` in `docs/lab/paper/exp/x8-results.json`. These are evidence
    records, not test pins. Track B treats a re-run of them on Linux as a line-ending difference
    (reproduction-rules section 3), not a mismatch. Research owns these files (and the lit folder is moving to
    `evidence/literature`).
- 155 further files are pinned by their LF hash. That is safe in an LF checkout, and their Windows readers already
  normalise (the tests pass on Windows).

---

## Summary

| Chore | Items | Estimate | Split |
|---|---|---|---|
| C45 | B1, raw-CR rule, B4, B5, five configure warnings | 4.5 h | no |
| C46 | T3, T2 runner (fp flag, home path), T8, T6, T7 | 6.5 h | C46a (T3, T2, T8) 3.5 h; C46b (T6, T7) 3-3.5 h, time-boxed, needs a Linux sanitizer run |
| C47 | B6-B11, T2 plant.py, T9, T10, T11 | 12.5 h | C47a (B9 seam and 16 tools) 5 h; C47b (B6, B7, B8, B10, B11, plant.py, T9) 3.5 h; C47c (T10, T11) 4 h |
| C48 | T4, T5 | 4.5 h | no (start after chore/c42-c30-crt-parity merges) |

Order: C45 first, because B5 (`midigenesis_ws`) hides about 130 failures and several T10 rows. C47a and C46a in
parallel after it (disjoint files, apart from C47a's additions to platform.h). C48-1 early, because it removes the T4
part of several T10 and T11 rows. C46b and the T9 recording need a Linux run.

Freeze-sensitive items (they change a file whose bytes or behaviour can reach Windows evidence):

1. C46a-2 home path: edits `scripts/experiments/run_experiment.py`, so `scripts_r6_sha256` of later manifests changes.
   Windows runs of record (`--bin-root` inside the root) do not change behaviour. Land it before the MG-769 candidate
   SHA or drop it.
2. C46a-2 fp flag: edits `src/core/build_provenance.cpp` (mg_core) and `cmake/MidiGenesisCompilerFlags.cmake`. MSVC
   branches come first and the new definition is non-MSVC only, so the Windows `--version --json` stays identical. The
   CMake file is a build input, so it falls under the "no build-input merges in the evidence window" rule.
3. MG-985 (not a C4x chore, noted here): normalising `src/mgl/diagnostic.cpp` (CR CR LF lines) touches an mg_core
   source. Its outputs do not change (no `__LINE__`), but it is a build input.
4. C48-2: any product-side fix for core.metric_baseline (if the 1-ulp difference is an order or tie issue, not libm)
   must keep the Windows baseline byte-identical; the test-side tolerance path changes nothing on Windows.
5. C47b-7 record/13: the COMPARE_FILES hash is re-recorded over LF-normalised bytes, which changes one Windows fixture
   (test-only, listed in fixture-changes.md). Every other Windows fixture stays byte-identical through the
   `.posix.txt` variants.

No other brief changes Windows behaviour or a pinned output.
