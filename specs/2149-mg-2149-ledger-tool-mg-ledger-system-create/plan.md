# Implementation Plan: research ledger evidence pointers and free-text statuses

**Branch**: `feat/g-tooling-checks` (ledger MG-2149) | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Extend the part `ledger` of `mg_repo_check research-records` (tools/repo_check/checks/research_ledger.cpp, MG-3444):
read each evidence text into pointers, fail on malformed pointers, count pointer kinds in one line printed before the OK
line, and add planted cases for free-text statuses and every pointer kind. Register CTest
`backlog.cap_0517.ac01_add_checker_research_ledger` (`research-records --self-test`) in a new batch file.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: tools/repo_check/repo_check.h (readJson, TempTree, Cases, Reporter)
**Storage**: none | **Testing**: CTest `backlog.cap_0517.ac01_add_checker_research_ledger` (planted cases only)
**Target Platform**: Windows x64; Linux, macOS CI | **Project Type**: repository tool
**Performance Goals**: self-test under 30 s | **Constraints**: read-only, no regex library (plain character tests), no process
**Scale/Scope**: about 90 lines of check, 60 lines of planted cases

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ in an existing tool, no Python |
| II Offline, deterministic | Pass |
| V Proportionate verification | Pass: planted cases for each rule; the research file is never read by CTest |
| VI Honest claims | Pass: prose-only evidence is counted, not called a pointer |
| VII Privacy, licence | Pass |

Post-design re-check: unchanged.

## Design

1. `evidencePointers(text)`: split at spaces and tabs; strip leading `(` and trailing `,;:)`; a word is a commit when it
   is 7 to 40 characters of `0-9a-f` with at least one letter and one digit; otherwise drop a trailing `:N`, `:N-M` or
   `#anchor` for the path test; a path holds a `/` or ends in `.` plus 1 to 5 letters or digits, and holds a lower-case
   letter.
2. `pointerProblem(word)`: `absolute` (leading `/`, or a letter then `:` at the start), `written with a backslash`,
   `outside the repository` (a `..` segment), `line 0` (`:0` or `:0-`). Checked in that order; one failure per pointer.
3. Failures are named `<item>: evidence pointer "<word>" is <reason>` and join the other failures (all listed).
4. On success: `research ledger evidence: <n> entries, <p> with a pointer (<f> paths, <c> commits), <t> text only`, then
   the unchanged OK line. The planted `ledger/good` and `ledger/moved` cases get the new line.
5. Status handling stays the exact match of MG-3444; new planted cases cover the free-text forms.

## Project Structure

```text
tools/repo_check/checks/research_ledger.cpp            # pointer reading, failures, line, planted cases
tests/repo_check/batches/mg-2149.cmake                  # new: backlog.cap_0517.ac01_add_checker_research_ledger
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # only if the core filter drops the test (checked at configure)
```

Contract: [contracts/ledger-evidence.md](contracts/ledger-evidence.md).
