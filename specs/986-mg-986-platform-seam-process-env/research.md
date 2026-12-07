# Research: MG-986 platform seam

## R1 Library placement
- Decision: separate static library `mg_platform` (src/platform), linked PUBLIC by mg_core; header under include/midigenesis/core/.
- Rationale: mg_ledger_lib and mg_job_run link no mg_core by design (ordered JSON, tiny tool); a seam inside mg_core would force them to link the whole core.
- Alternatives: header-only inline seam (would put `<windows.h>` in a public header; rejected); sources inside src/core (globbed into mg_core; rejected).

## R2 Selecting the implementation
- Decision: CMake picks platform_windows.cpp or platform_posix.cpp with `if(WIN32)`; the header alone tests `_WIN32` to define `kWindows` and the constexpr traits.
- Rationale: no `#ifdef` inside implementation files; one macro test in the tree for the seam.
- Alternatives: one source with `#ifdef` blocks (the scattered pattern the plan removes).

## R3 Program start
- Decision: primitive `runShellPipe(commandLine)` (Windows `_wpopen` of `"` + command + `"` in binary mode, UTF-8/WTF-8 to UTF-16 by a small hand decoder that keeps lone surrogates; POSIX `popen` + `WIFEXITED/WEXITSTATUS`), `quoteArgument` with the exact mg_ledger rules (Windows: refuse `"`, `%`, NUL, CR, LF; double trailing backslashes; POSIX: single quotes with `'\''`), and a portable `runCommand` (stdin and stderr through unique temp files, optional working directory switched and restored).
- Rationale: identical behaviour to tools/ledger/process.cpp, which MG-987 moves onto it.
- Alternatives: CreateProcessW / posix_spawn (new behaviour, more code; rejected for now).

## R4 Environment
- Decision: Windows `_wdupenv_s` / `_wputenv_s` with UTF-8 conversion (`_wputenv_s(name, L"")` removes); POSIX `getenv` / `setenv(…,1)` / `unsetenv`.
- Rationale: `_wgetenv` triggers C4996 under /W4 /WX; wide calls keep non-ASCII values.

## R5 Error mode
- Decision: `suppressErrorDialogs()` = `SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX)` on Windows (the flags used by mg_job_run and the launchers), no-op on POSIX; `errorDialogsSuppressed()` reports the state (always true on POSIX).

## R6 Time
- Decision: `utcCalendar(time_t)` = `gmtime_s` / `gmtime_r`; `processCpuTimes()` = `GetProcessTimes` (same FILETIME*1e-7 conversion and source strings) / `getrusage(RUSAGE_SELF)` (source `getrusage`).
- Rationale: byte-identical Windows report strings; better POSIX numbers (clarification 1).

## R7 Identity pins
- Decision: the identity test runs tests/fixtures/campaign_small.json through `runCampaign`, then hashes campaign.json, jobs/<id>/best.mid, the projection of jobs/<id>/result.json and checkpoint.json without `wallSeconds`, `sessions` and `integritySha256` (canonical `Json::dump()`), and compares with pins recorded from the base build edd176914 before campaign.cpp changes.
- Rationale: timing fields vary by run; everything else is deterministic by MG-129 design.
