# Implementation Plan: A withdrawal after the yes to connect wins

**Branch**: `feat/mg-5303-connect-yes-withdrawn` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5303-mg-5303-connect-yes-later-withdrawal/spec.md`

## Summary

The program notes the state of the withdrawals at the press of **Connect** (and of **Use (model)**) and keeps it for the attempt. Before the key is stored it looks whether a later withdrawal covers the permission. The permission is then stored with the noted number, so that MG-4365's own rule decides, whatever comes in between. After storing it the program looks once more and takes the attempt back when the permission doesn't count.

## Technical Context

**Language/Version**: C++20, Qt 6 for the window and the commit step

**Primary Dependencies**: none new

**Storage**: the shared consent file and the folder of withdrawals (MG-4365); no format changes

**Testing**: CTest. `core.claude_connect`, `backlog.mg_4365.*` (no Qt), `test_claude_connect`, `test_connect_claude_dialog` (Qt, offscreen). Scripted model lists, a key store in memory, a folder of their own

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop application with command line tools

**Performance Goals**: at a press one more listing of a small folder, some milliseconds

**Constraints**: mg_core without Qt; no network in tests; no new sentence; stored bytes as before when nobody withdraws

**Scale/Scope**: six source files with their headers, one line in the paid test client, four test files

## Constitution Check

*GATE: passed before the research and again after the design.*

- **I, II**: C++ only; the rule sits in mg_core, which stays free of Qt. No composition output changes.
- **III**: a recorded consent stays a condition for every request. The feature makes it stricter. No request is added, repeated or sent elsewhere.
- **V**: tests first, on the old code, through functions that it already has; then the code. A planted fault is described and not run without the owner's yes.
- **VII**: the noted state holds numbers only, no key, account or path.
- **Workflow**: full Spec Kit; an outside reader judges the checklists.

No violation.

## Design

1. **Noting the yes (mg_core).** `YesMoment` holds the number of the last stored withdrawal and the program's own order number for those that couldn't be stored. `WithdrawalsView::moment()` gives it for a view that was just read.
2. **Looking later (mg_core).** `WithdrawalsView::since(subject, yes)` answers with the three known words: counts, taken back, in doubt. It walks the entries after the noted number, with the loop that `standing` uses; both share one function.
3. **Storing with the noted yes (mg_core).** `recordProvider`, `update` and `rewrite` take an optional `YesMoment`. Without one they note it at their start, as today. The number goes to `noteForNewConsent` as before. `rememberYes` takes the order number of the yes: today it writes "now", which would step over a withdrawal that came after the yes and couldn't be stored.
4. **The window's store.** `ConsentStore::yesNow()`, `standingSince(request, yes)`, and `grant(request, scope, yes)`.
5. **The connector.** Two new functions of the commit port, both with a default that does nothing, so that every other port stays as it is: `noteYes()` and `yesStands(model)`. `connect()` calls `noteYes()` before it asks for the list. `commit()` calls `yesStands()` before it stores the key. An answer with the code `connect.consent_withdrawn`, from there or from `recordConsent`, becomes the cancelled kind; every other error stays "could not be saved".
6. **The studio's commit port.** `noteYes()` keeps the moment, or the error when the record can't be read. `yesStands()`: a permission that counts now is enough; else a kept error or a doubt gives the code of the record and today's words, and a later withdrawal gives `connect.consent_withdrawn`. `recordConsent()` stores with the moment and asks the same question again; without a known moment it stores no new permission. A port whose `noteYes()` was never called behaves as today.
7. **The window.** `startConnect()` calls `noteYes()` beside `pinnedModel()`, on the window's thread. `acceptOffered()` calls it at its press.
8. **The paid test client** uses `validate` and `commit` by themselves; it gets one line before `validate`.

## Project Structure

### Documentation (this feature)

```text
specs/5303-mg-5303-connect-yes-later-withdrawal/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/yes-moment.md
└── checklists/requirements.md, consent.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/consent_withdrawals.h, src/workspace/consent_withdrawals.cpp   design 1 to 3
include/midigenesis/workspace/consent_store.h, src/workspace/consent_store.cpp               design 3
include/midigenesis/qt/consent.h, src/qt/consent.cpp                                         design 4
include/midigenesis/ai/claude_connect.h, src/ai/provider/claude_connect.cpp                  design 5
include/midigenesis/qt/claude_connect_service.h, src/qt/claude_connect_service.cpp           design 6
src/gui/connect_claude_dialog.cpp                                                            design 7
tests/tools/real_validation.cpp                                                              design 8
tests/qt/test_claude_connect.cpp, tests/gui/test_connect_claude_dialog.cpp,
tests/core_standalone/claude_connect_check.cpp, tests/core_standalone/mg4365_withdrawal_check.cpp
```

**Structure Decision**: no new file under `src/`; each part goes where the rule or the step already is.

## Complexity Tracking

No entry.
