# Implementation Plan: A withdrawn consent never comes back by itself (MG-4365)

**Branch**: `spec/next-consent` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4365-mg-4365-withdrawn-consent-stays-withdrawn/spec.md`

## Summary

Withdrawals become numbered entries that are only ever added. A consent notes the last number when it is given and counts only while no later entry
covers it. All readers of consents ask the record before each send. The lock of the shared file gets an owner.

## Technical Context

**Language/Version**: C++20; Qt 6 only in the window's readers

**Primary Dependencies**: none added

**Storage**: folder `consent-withdrawals` beside `consent-store.json`; the optional field `after` in the four kinds of consent files

**Testing**: a test program without Qt with two processes, `tests/core_standalone/mg4365_withdrawal_check.cpp`; window tests in `tests/qt`; named
tests `backlog.mg_4365.*`

**Target Platform**: Windows x64 is of record; Linux and macOS share the code and have their own naming step

**Project Type**: desktop program and command line

**Performance Goals**: one listing of a small folder per send

**Constraints**: no changed bytes without a withdrawal; no changed consent words; one new command (the lead, 2026-12-23)

**Scale/Scope**: one new core file, five readers, one lock, two documents

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- II, offline and Qt-free core: the record is in `src/workspace`, without Qt and network. PASS
- III, consent before a provider: stricter. PASS
- V, honest verification: two real processes; the sleep is a stop at a named step, not a guess with timers. PASS
- VII, privacy: entries hold no key, account, song name or path. PASS
- Older files stay readable; older programs ask once more. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4365-mg-4365-withdrawn-consent-stays-withdrawn/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/consent-rule.md  contracts/withdrawal-record.md  contracts/withdraw-command.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/consent_withdrawals.h, src/workspace/consent_withdrawals.cpp    new: the record and the rule's fourth condition
include/midigenesis/workspace/consent_store.h, src/workspace/consent_store.cpp                `after`, covered grants left out, owner of the lock
include/midigenesis/qt/consent.h, src/qt/consent.cpp                                          withdraw writes an entry; session consents; check before each send
src/qt/claude_connect_service.cpp                                                             undo without a withdrawal
src/qt/cli_studio_route.cpp                                                                   `after`; asks the record; Withdraw writes an entry
src/ai/api_verb_route.cpp, src/ai/factory/factory_run.cpp                                     `after`; ask the record
src/cli/studio/studio_provider.cpp                                                            the code for doubt; `studio consent withdraw`
docs/cli/README.md, docs/guides/privacy-security.md
tests/core_standalone/mg4365_withdrawal_check.cpp, tests/qt/test_consent.cpp, tests/qt/test_consent_gate.cpp, tests/qt/test_claude_cli_studio_route.cpp
```

**Structure Decision**: one object per consent place, safe to use from several threads. The AI verbs, Claude Code and the batches get the place from
their caller; the command line uses the same place as its other consent commands.

## Complexity Tracking

None.
