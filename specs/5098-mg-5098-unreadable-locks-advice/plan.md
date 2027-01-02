# Implementation Plan: Region locks that can't be read are not answered with "Unlock it" before a request to an AI

**Branch**: `feat/mg-5098-unreadable-locks` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5098-mg-5098-unreadable-locks-advice/spec.md`

## Summary

The reason and the ways out move to the core, beside the code that reads region locks. The check of MG-4740 uses them when the locks can't be read, so all its callers get
the right words at once, Compose in the main window (MG-4883) included. The window code of MG-4362 US7 uses the same function.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: none new; the core part has no Qt

**Storage**: nothing changes

**Testing**: the core check programs; Qt Test offscreen with a MOCK model

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop app with a Qt-free core

**Performance Goals**: none; the stored locks are read once more only after a refusal

**Constraints**: offline; no key store; no text sent to an AI changes

**Scale/Scope**: one constant, one function, two branches in the check, two places that use them instead of their own text

## Constitution Check

| Principle | Result |
|-----------|--------|
| I Native toolchains | Pass: no platform code |
| II Local-first | Pass: no connection; `mg_core` stays without Qt |
| III Modular | Pass: the words lie in one place, below all users |
| IV MIDI correctness | Not touched |
| V Honest verification | Pass: each way in is tested, a planted fault per rule, MOCK named |
| VI Honest quality | Pass: the message names only ways out that work |
| VII Privacy | Pass: the stored text of the locks is not shown |

After the design: unchanged, no violation.

## Project Structure

```text
include/midigenesis/core/region_locks.h, src/core/region_locks.cpp   # the reason and the ways out
src/workspace/lock_send_check.cpp                                    # both refusals use them
src/orchestration/contextual_actions.cpp                             # its own earlier refusal
src/orchestration/session_locks.cpp                                  # its reason comes from there
src/gui/lock_in_the_way.h                                            # its ways out come from there
tests/core/test_lock_send_check.cpp, test_ai_verbs.cpp, test_proof_e_flow.cpp
tests/core_standalone/contextual_actions_check.cpp
tests/gui/test_mg4883_compose_asks_locks.cpp, tests/qt/CMakeLists.txt
```

**Structure Decision**: the tests go into the files that already test each way in with an ordinary lock.
