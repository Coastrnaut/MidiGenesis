# Implementation Plan: Restore's report knows the transcript cipher

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Pass this platform's transcript cipher into the archive-open report built by `midigenesis_ws restore`, so only transcripts this
account cannot open are counted as protected. One call site; output wording unchanged.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `buildArchiveOpenReport(reader, policy, cipher)` (include/midigenesis/workspace/archive_open_report.h:47);
`qt::makePlatformTranscriptCipher()` (include/midigenesis/qt/transcript_cipher.h:42), already linked into mg_ws_cli
(src/cli_ws/CMakeLists.txt:13)

**Storage**: none (read-only report)

**Testing**: the restore command run as a CTest command test, plus tests/core_standalone/archive_open_report_check.cpp for the
counting with a stand-in cipher

**Target Platform**: Windows x64 (record; DPAPI), Linux and macOS (unavailable cipher: unchanged counts)

**Constraints**: no transcript text printed or written; restore result and exit code unchanged

**Scale/Scope**: 1 source line plus its include; 1-2 tests

## Where the change goes (read at the copy's commit)

- `src/cli_ws/ws_cli.cpp:973`: create the platform cipher once before the report and pass it as the third argument.
- No change in src/workspace (Qt-free core keeps its optional cipher parameter).

## Constitution Check

- II Qt-free core: the core function is unchanged; the cipher comes from mg_qtsupport, already linked into the command. Pass.
- VII Privacy: only counting; decrypted text stays in memory and is dropped. Pass.
- I Platforms: Linux/macOS keep the unavailable cipher; Windows outputs change only where they were wrong. Pass.

## Project Structure

```text
src/cli_ws/ws_cli.cpp                                  # pass the cipher
tests/core_standalone/archive_open_report_check.cpp    # counting with a stand-in cipher (exists)
tests/<cli_ws test folder>                             # restore command test with one openable and one foreign transcript
```

## Complexity Tracking

None.
