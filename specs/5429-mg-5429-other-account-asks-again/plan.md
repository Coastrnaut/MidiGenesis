# Implementation Plan: Another account or key asks before it pays

**Branch**: `feat/mg-5429-other-account` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5429-mg-5429-other-account-asks-again/spec.md`

## Summary

One small class decides whether the paying account is still the one that was shown, asks the question, and answers the last check before a
request. The Models panel makes it, because the Models panel knows the account in use. The names of the AI of MG-4844 carry it, so the places
that compare the AI today compare the account too.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets for the pages; mg_core (no Qt) for the checksum

**Storage**: one optional text field in the approval of a plan and in the record of a run; older files stay readable

**Testing**: CTest with Qt Test, offscreen; invented keys, a credential store in memory, stand-in adapter

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: desktop studio over one core library

**Performance Goals**: none; one read of the key per press and per request

**Constraints**: the bytes of a request, consent, budget and network paths stay as they are; the last check runs on the thread that sends

**Scale/Scope**: about 10 program files

## Constitution Check

*GATE: passed before Phase 0; checked again after Phase 1 with the same result.*

- **Platforms, core**: the core gets a checksum and a comparison, no Qt.
- **Offline default, consent, spend**: fewer requests, never more; no silent switch; no resend.
- **Secrets**: no key in a text, log or file; the salted checksum of MG-4337 is reused.
- **Honest claims**: no quality claim; stand-ins are named as such.

## Project Structure

```text
include/midigenesis/ai/keyfile.h, src/ai/keys/keyfile.cpp   ShownAccount, shownAccount(), sameAccount(); moved from the verb route
src/ai/api_verb_route.cpp                                   uses them
src/gui/account_in_use.h                                    AccountInUse: same, ask, last check
src/gui/panels.h, panels.cpp                                makes it for the account in use; the question box
src/gui/ai_connection.h, .cpp                               names it; region actions
src/gui/ai_song_flow.h, .cpp                                plan request, Approve, Start generation
src/gui/composer_session.h, .cpp                            Session tab, Resume, every request of a run
src/gui/mainwindow.cpp                                      gives it to the Session tab
include/midigenesis/orchestration/llm_song_plan.h, .cpp     the checksum in the approval
tests/core_standalone, tests/gui, tests/support, tests/qt/CMakeLists.txt
```

**Structure Decision**: the existing folders; one new header.

## Complexity Tracking

None.
