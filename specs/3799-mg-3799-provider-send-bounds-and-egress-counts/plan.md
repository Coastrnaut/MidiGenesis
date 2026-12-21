# Implementation Plan: Bounds and separate counts for requests to AI providers

**Branch**: `feat/g-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/3799-mg-3799-provider-send-bounds-and-egress-counts/spec.md`

## Summary

The address rules, the refusal of redirects and the input limit exist. This feature proves them on every route that uses
the program's network function, with stand-in servers that count connections. What is missing is the report. A small
Qt-free book keeps one entry per route. The shared provider chain fills it after each request from three places that
already know the facts: the privacy step (replacements, cut text), the address rules (bind check) and the network
function (requests started, counted per thread so that two routes at once do not mix). The provider window shows it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: the core JSON type; Qt 6 for the chain, the network function and the window

**Storage**: none; the report lives in memory

**Testing**: CTest programs: two in the Qt runner, one in the studio runner

**Target Platform**: Windows x64 (record); Linux and macOS development

**Project Type**: desktop application with command line tools

**Performance Goals**: none; a few additions per request

**Constraints**: no provider contact; no text, address or key in the report; limits and consent unchanged

**Scale/Scope**: 1 core type, 1 per-thread count, 1 hook in the chain, 1 text

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Offline, deterministic core | Pass: the book is Qt-free; the core does not link Qt |
| III Optional integrations | Pass: no new contact; consent, limits and offline default unchanged |
| V Honest verification | Pass: stand-ins count what arrives; planted faults named as such |
| VI No unsupported claims | Pass: a figure that cannot be measured is "not counted" |
| VII Provenance and privacy | Pass: counts, route and model names only |

After Phase 1: unchanged.

## Project Structure

```text
specs/3799-mg-3799-provider-send-bounds-and-egress-counts/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
  contracts/send-report.md, checklists/requirements.md, checklists/privacy.md
include/midigenesis/ai/send_report.h, src/ai/consent/send_report.cpp   the book and its wording
include/midigenesis/ai/privacy.h, src/ai/consent/privacy.cpp           number of prepared requests
include/midigenesis/qt/transport_counters.h, src/qt/transport_counters.cpp   per-thread count of started requests
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp   the chain fills the factory's book
src/gui/provider_studio.h, src/gui/provider_studio.cpp                 the report in words
tests/qt/test_allowlist_no_bypass.cpp                                  backlog.r8_350.ac02
tests/qt/test_send_report.cpp                                          backlog.r8_350.ac03, ac04 (chain part)
tests/gui/test_send_report_window.cpp                                  backlog.r8_350.ac04_window (companion)
tests/qt/CMakeLists.txt                                                registrations
docs/guides/privacy-security.md                                        one paragraph
```

**Structure Decision**: one book per provider factory. The studio has one factory, so its window sees every route.

## Complexity Tracking

None.
