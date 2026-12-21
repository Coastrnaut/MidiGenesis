# Implementation Plan: Prompt caching setting, opt-in batch route and uncached-equivalent counters

**Branch**: `feat/g-privacy` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/1330-mg-1330-cache-prefix-batch-opt-in/spec.md`

## Summary

The Claude settings gain two stored switches, caching and batch opt-in, both off. The provider chain sets the caching flag
on each Claude request at its outermost point, so the audit fingerprint, the budget check, the preview and the sent body
all see it. The worst-case cost of a cached request uses the dearer of the input and cache-write price.

A Qt-free batch sender makes an offer, accepts it on an explicit yes, checks again, saves its record and submits once
through a route it is given. It collects results by name, books each request, and keeps submitted but unbooked work counted
against every limit. Only mock and replay routes exist. An uncached-equivalent counter is computed from the budget
attempts; the provider window shows it and the batch route adds to it.

The study usage file already has the cache-write columns (MG-1134) and its reader already refuses a missing column or
value (MG-1153, `mg_evidence token-bound`). AC-4 needs a test of both on planted records, no new code.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (Qt-free) for offer, sender and counter; Qt 6 for settings, chain and window

**Storage**: provider settings (existing settings file); the batch record goes to a save function the caller supplies

**Testing**: CTest programs in the core, Qt and studio runners; one script over `mg_evidence`

**Target Platform**: Windows x64 (record); Linux and macOS development

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: none; the checks are linear in the number of requests (at most 100)

**Constraints**: no provider contact; caching off keeps request bytes and fingerprints; no silent route change

**Scale/Scope**: 4 new source files, about 10 edited, 4 named tests and 2 companions

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Offline, deterministic core | Pass: offer, sender and counter are Qt-free and take their route, time-free |
| III Optional integrations | Pass: both switches off; no live batch route; refusals never pick another route |
| V Honest verification | Pass: planted and replayed inputs, named as such; each AC test is shown to fail when its step is skipped |
| VI No unsupported claims | Pass: no saving is claimed; unknown costs are counted as unknown |
| VII Provenance and privacy | Pass: requests go through the existing privacy filter; the record holds names and fingerprints only |
| Spec Kit workflow | Deviation, recorded: the first version was written directly (spec.md, Process record) |

After Phase 1: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/1330-mg-1330-cache-prefix-batch-opt-in/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analysis.md
  contracts/batch-and-counter.md
  checklists/requirements.md, provider.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/uncached_equivalent.h, src/ai/keys/uncached_equivalent.cpp      new: counter
include/midigenesis/ai/batch_send.h, src/ai/provider/batch_send.cpp                    new: offer and sender
include/midigenesis/ai/batch_route.h, src/ai/provider/batch_route.cpp                  decision for n requests, allowance
src/ai/keys/budget.cpp, src/workspace/provider_budget.cpp                              worst case of a cached request
include/midigenesis/qt/providersettings.h, src/qt/providersettings.cpp                 the two switches
include/midigenesis/qt/claude.h, src/qt/provider_factory.cpp                           flag set by the chain
src/gui/panels.h, panels.cpp                                                          caching checkbox
src/gui/provider_studio.h, provider_studio.cpp                                         counter, cache prices, batch part
include/midigenesis/qt/studioprefs.h, src/qt/studioprefs.cpp                           cache prices
tests/core_standalone/batch_route_check.cpp, uncached_equivalent_check.cpp, study_cache_write_check.cpp
tests/qt/test_cache_prefix_body.cpp, tests/gui/test_uncached_counter.cpp
tests/evidence/token_bound/cache_write.cmake
tests/privacy_provider.cmake, tests/evidence/CMakeLists.txt, tests/qt/CMakeLists.txt (named tests)
```

**Structure Decision**: new headers for the new parts, so the widely included budget and provider headers stay unchanged.

## Complexity Tracking

None.
