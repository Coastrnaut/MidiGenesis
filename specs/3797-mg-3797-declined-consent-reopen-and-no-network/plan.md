# Implementation Plan: Reopening after a declined AI offer, and no contact from ordinary actions

**Branch**: `feat/g-privacy` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/3797-mg-3797-declined-consent-reopen-and-no-network/spec.md`

## Summary

Most of the wanted behaviour exists (MG-585, MG-603, MG-404) but nothing checks it across a restart or per action. Two
offscreen window tests are added. Reading the code found one gap: the tour window records its end only when it is closed
itself, so closing the studio with the tour open leaves it "not seen" and it is offered again. The window now ends an open
tour when it closes.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 studio window; the existing transport counters

**Storage**: existing user settings and song folder, no new keys

**Testing**: CTest programs in the studio runner, offscreen

**Target Platform**: Windows x64 (record); Linux and macOS development

**Project Type**: desktop application

**Performance Goals**: none

**Constraints**: no provider contact; the real key store is never read (in-memory store)

**Scale/Scope**: 1 small product change, 1 new test file with 2 named tests

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Offline, deterministic core | Pass: the core is not changed |
| III Optional integrations | Pass: offline default and consent rules unchanged; both are what the tests check |
| V Honest verification | Pass: planted answers and a planted, refused request, named as such; each test is shown to fail |
| VI No unsupported claims | Pass: "no contact" is claimed for the three actions and the restart only |
| VII Provenance and privacy | Pass: no key text; the store holds a made-up value |

After Phase 1: unchanged.

## Project Structure

```text
specs/3797-mg-3797-declined-consent-reopen-and-no-network/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
  checklists/requirements.md, privacy.md
src/gui/mainwindow.cpp                         end an open tour when the window closes
tests/gui/test_declined_offer_reopen.cpp       both tests
tests/qt/CMakeLists.txt                        two named registrations
docs/guides/quickstart.md                      closing the studio ends the tour
```

**Structure Decision**: one test file, because both tests share the window set-up and the counting key store.

## Complexity Tracking

None.
