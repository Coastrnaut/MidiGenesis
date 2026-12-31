# Implementation Plan: A person can run the diagnosis of cut-off replies (MG-4907)

**Branch**: `feat/mg-4907-diagnosis` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

One new Qt-free unit, `reply_records`, turns stored records into MG-2871's facts and adds up a folder. The command
`midigenesis replies` prints its result; the real validation tool calls the same unit when it writes an answer's log line and
its result file. MG-2871's rules (`diagnoseReply`) stay the only place that decides a status.

## Technical Context

**Language/Version**: C++20 (MSVC primary, GCC/Clang)
**Primary Dependencies**: `truncation_diagnosis.h` (MG-2871), `midigenesis/ai/factory.h` (`cellStates`, `attemptFolder`), `core/json.h`, `core/text.h`
**Storage**: none new; new keys on the `result` lines of `wire.jsonl`, new key `reply_diagnosis` in `result.json`
**Testing**: `tests/core_standalone/reply_records_check.cpp` (Qt-free, planted folders), `tests/cli/replies.cmake` (the real binary), one
new case in `tests/qt/test_real_validation_role_outcomes.cpp` (stand-in answers only)
**Target Platform**: Windows x64, Linux and macOS dev
**Project Type**: desktop app with a Qt-free core and a command line
**Constraints**: reads only; no network, no key, no lock; the spend file's lines stay byte for byte the same
**Scale/Scope**: one header, one source, one command file, one hook in each of the two places where the tool writes an answer's line, four result files

## Constitution Check

- Qt-free, offline core: the unit is in mg_core and opens files only. Pass.
- Spend safety: no reservation, booking, settlement or stop is touched; the diagnosis goes on the log line after the spend line was made. Pass.
- Evidence honesty: a missing fact is `unknown`, a mock run is named. Pass.
- Real runs: `mg_real_run` isn't started by anything here; tests call the library in process with the mock adapter. Pass.

## Design

1. **Facts on the line** (`addReplyFacts(line, response, toolsOffered)`): `visible_chars`, `tools_offered`, `reasoning_reported`,
   `notes_parsed` (only when the form can hold note entries), `candidates` (only when the answer has such a list), `diagnosis`.
2. **Reading a line** (`diagnoseLine`): the stop reason's spellings of local servers (`length`, `content_filter`) are read as the Claude names.
   HTTP status: the failure's own when given; else 200 when the answer was ok or a stop reason came; else 0, which is a provider error, unless the arrival is uncertain (ruling 589: `uncertainEnd`).
   Without `visible_chars`, a refusal, an error, an answer with a tool call and the two "no answer" codes are certain; the rest is `unknown`.
3. **A folder**: `run.json` of a factory run → its songs and attempts; else `wire.jsonl` → its result lines, each id once, with `result.json`
   for the plan's state, the roles' fallbacks and the mock mark; else refused with `replies.folder`.
4. **Result file**: `repliesOfLog(text, out)` over the whole log, so a resumed run counts all its parts, as `wire_log_totals` does.

## Project Structure

```text
include/midigenesis/orchestration/reply_records.h    # new
src/orchestration/reply_records.cpp                  # new
src/cli/replies_cli.cpp                              # new: runRepliesCommand
src/cli/main.cpp                                     # the command's row, usage line and call
tests/tools/real_validation.cpp                      # two log lines, four result files
tests/core_standalone/reply_records_check.cpp        # backlog.mg4907.ac01
tests/cli/replies.cmake                              # cli.mg4907_replies
tests/qt/test_real_validation_role_outcomes.cpp      # backlog.mg4907.ac02
docs/cli/README.md                                   # the command
```

## Complexity Tracking

None.
