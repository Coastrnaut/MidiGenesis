# Contract: mg::platform seam (include/midigenesis/core/platform.h)

| Item | Windows | POSIX |
|---|---|---|
| `kPlatformName` | `windows` | `posix` |
| `kExecutableSuffix` | `.exe` | empty |
| `kTextNewline` / `toTextNewlines` | CRLF (every LF becomes CRLF, existing CR kept) | LF (unchanged) |
| `kCaseInsensitiveFileNames` | true | false |
| `getEnv(name)` | `_wdupenv_s`, UTF-8 in/out; nullopt when unset | `getenv`; nullopt when unset |
| `setEnv(name, value)` | `_wputenv_s`; empty value is stored as unset (C runtime rule) | `setenv(..., 1)`; empty value kept |
| `unsetEnv(name)` | `_wputenv_s(name, L"")` | `unsetenv` |
| `suppressErrorDialogs()` | `SetErrorMode(SEM_FAILCRITICALERRORS \| SEM_NOGPFAULTERRORBOX \| SEM_NOOPENFILEERRORBOX)` | no-op |
| `errorDialogsSuppressed()` | all three flags set in `GetErrorMode()` | true |
| `utcCalendar(t)` | `gmtime_s` | `gmtime_r` |
| `processCpuTimes()` | `GetProcessTimes`, FILETIME x 1e-7 s; source `GetProcessTimes` / `GetProcessTimes failed` | `getrusage(RUSAGE_SELF)`; source `getrusage` / `getrusage failed` |
| `quoteArgument(a)` | nullopt for NUL, CR, LF, `"`, `%`; else `"…"` with trailing backslashes doubled | nullopt for NUL, CR, LF; else `'…'` with `'` as `'\''` |
| `runShellPipe(cmd)` | `_wpopen(L"\"" + utf16(cmd) + L"\"", L"rb")`, exit = `_pclose` | `popen(cmd, "r")`, exit = `WEXITSTATUS` or -1 |
| `runCommand(program, args, opts)` | portable: quote all, stdin `<file`, stderr `2>file`, temp files removed | same |

Failures: an unquotable argument, a failed temp-file write or a failed working-directory switch return `exitCode = -1`,
empty output, nothing started. No function throws. Environment values are never logged by the seam.
