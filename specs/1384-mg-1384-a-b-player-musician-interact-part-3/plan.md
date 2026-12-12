# Implementation Plan: A fair pair of candidates from one seed

**Branch**: `feat/b1000-studio-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Add one Qt-free function that makes two stored candidates from one starting version, track, bar range and seed: first the plain offline generation through the existing contextual action, then a second job on the same task with the chosen setting. A second function reads the recorded origin of any candidate. The A/B page offers the request and shows both origins.

## Technical Context

**Language/Version**: C++20 (MSVC)

**Primary Dependencies**: Qt 6 Widgets for the panels only; every rule and calculation is Qt-free

**Storage**: the existing task, job and candidate records; no new record kind

**Testing**: Qt Test (offscreen) and Qt-free check programs; written, run deferred to the final test run

**Target Platform**: Windows x64; the code holds no platform branch

**Project Type**: desktop application

**Performance Goals**: no noticeable wait in the studio window; the request runs on the window's thread like the existing context actions, for one track at a time

**Constraints**: offline; the person's song is never changed; both jobs name the same starting version

**Scale/Scope**: one core header and source, one group of controls, one line of text per side

## Constitution Check

- I (native toolchains): C++ only, in existing targets. Pass.
- II (offline, deterministic core): no provider call; equal input gives equal output. Pass.
- III (modules): rules and calculations in `mg_core`, widgets in the studio library. Pass.
- IV (MIDI correctness, locks): locks and bar limits are checked by the existing job service before generation. Pass.
- V (test first): tests are written with the code; the run is deferred by the owner's rule of 2026-12-12. Pass, run open.
- VI (honest results): fairness is judged from the records, not from the request. Pass.
- VII (privacy, provenance): nothing leaves the computer; seed, tracks and method are in each record. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/orchestration/fair_ab.h          # request, origin, verdict
src/orchestration/fair_ab.cpp
src/gui/compare_dock.h/.cpp                          # request controls on the A/B page, origin text
src/gui/ab_audition_panel.h/.cpp                     # shows the origin text of both sides
tests/core_standalone/fair_ab_check.cpp              # cli.candidate.fair_ab_seed_lock
tests/ab_player.cmake                                # registers the check
tests/gui/test_ab_audition.cpp                       # fairPairInPanel
```

**Structure Decision**: a new small core file, because the rule must be testable without a window; the controls go into the existing dock page.

## Complexity Tracking

No violation.
