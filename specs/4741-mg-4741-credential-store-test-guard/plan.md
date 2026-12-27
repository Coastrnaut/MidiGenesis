# Implementation Plan: A test run can never read, overwrite or delete the person's stored keys

**Branch**: `feat/mg-4741-4742-test-guards` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4741-mg-4741-credential-store-test-guard/spec.md`

## Summary

One Qt-free rule says whether a stored-key target may be used now: with `MG_NO_LIVE_CALLS=1` only names below
`MidiGenesis/test/`. The three platform stores ask it before each call to the operating system; the command-line key ring gets a
thin guard around its store that asks the same rule. The Windows store gets a small interface for its three system calls, as the
macOS and Linux stores already have, so a recording stand-in can prove that no call was made.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows; GCC and Apple Clang on the development platforms)

**Primary Dependencies**: Qt 6 Core for the studio's stores; none for the rule and the key-ring guard

**Storage**: Windows Credential Manager, macOS Keychain, freedesktop Secret Service (existing; no format change)

**Testing**: CTest through the consolidated runners: one Qt-free check, one Qt test, one offscreen window test

**Target Platform**: Windows x64 of record; Linux x64 and macOS arm64

**Project Type**: desktop program with command-line tools

**Performance Goals**: one environment read per store call; no measurable change

**Constraints**: without the variable the same calls, answers, codes and messages; no test may have a real target name in front of
the real store, also when the guard is broken on purpose

**Scale/Scope**: 3 stores, 1 key-ring host, 2 "remove key" places, 1 existing test target renamed, 1 existing test given a test target

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: no new tool; platform code stays behind the existing seams |
| II Local-first core | Pass: the rule is Qt-free and does nothing without the variable |
| III Modular engines | Pass: `ai` holds the rule, `qt` and `cli_ws` call it; no new dependency direction |
| V Honest verification | Pass: each refusal has a planted fault; what cannot be planted safely is said (research R5) |
| VII Privacy | Pass: messages name the variable, never a key; the feature reduces access to stored secrets |

Re-check after design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4741-mg-4741-credential-store-test-guard/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
  contracts/credential-guard.md
  checklists/
```

### Source Code (repository root)

```text
include/midigenesis/ai/credential_guard.h   the rule and the key-ring guard (new)
src/ai/credential_guard.cpp
include/midigenesis/qt/credentials.h        Windows system-call interface; test factory for the platform store
src/qt/credentials.cpp                      Windows store asks the rule
src/qt/credentials_keychain.cpp             macOS store asks the rule
src/qt/credentials_secret_service.cpp       Linux store asks the rule
src/qt/ai_account.cpp                       "remove key" reports the refusal
src/gui/panels.cpp                          the same in the model manager
src/cli_ws/studio_host.cpp                  the key ring is wrapped where it is opened
tests/ai/credential_guard_check.cpp         rule, key-ring guard, wiring of the host (new)
tests/qt/test_mg4741_credential_guard.cpp   three stores, tokens, account service (new)
tests/gui/test_mg4741_window_default_store.cpp   a window with no store named (new)
tests/gui/test_provider_panel.cpp           test target renamed
tests/qt/key_custody_recovery_check.cpp     test target given
```

**Structure Decision**: the rule sits beside the live-call guard in `ai`, because both the Qt studio and the Qt-free host need it.

## Complexity Tracking

No violations.
