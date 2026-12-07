# Data model: MG-986

- **CpuTimes**: `userSeconds` (double, >= 0), `kernelSeconds` (double, >= 0), `source` (string: `GetProcessTimes`, `GetProcessTimes failed`, `getrusage`, `getrusage failed`).
- **CommandResult**: `exitCode` (int; -1 = not started or unquotable), `out` (raw stdout bytes), `err` (raw stderr bytes when captured).
- **CommandOptions**: `stdinText` (optional string; otherwise inherited), `captureStderr` (bool, default true; false = discarded to a temp file that is removed), `workingDirectory` (optional path; switched for the call and restored; single-threaded callers only).
- **Platform traits** (constexpr): `kWindows`, `kPlatformName` (`windows` | `posix`), `kExecutableSuffix` (`.exe` | ``), `kTextNewline` (`\r\n` | `\n`), `kCaseInsensitiveFileNames` (true | false).
- **Identity pins**: map file label -> SHA-256 hex (10 entries: campaign.json, 4 x best.mid, 4 x result projection, 1 checkpoint projection; campaign_report.json is not pinned because every session field is timing).
