# Implementation Plan: Factory extra checks (MG-3671)

**Branch**: `feat/mg-3657-factory-post` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

A written-grid expansion option (off by default) in the MG-3571 expander, and a Qt-free analysis module for unisons,
answers and the bend reset guard, wired into the MG-3657 post-step under `extras`.

## Technical Context

C++20, mg_core (chart reader/expander MG-3571, SMF reader); CTest; Windows x64 primary. Offline, Qt-free, no Python.
Thresholds as the harness: 15 ms, two per section, 45 and 60 ticks.

## Constitution Check

I native toolchain PASS; II offline/deterministic (same seed for both builds) PASS; III module in analysis/ PASS; IV
delivered bytes unchanged (option off by default, `cli.chart*` and midi golden tests cover it) PASS; V/VI planted tests,
facts are facts PASS; VII results name the MIDI sha256 PASS.

## Project Structure

```text
include/midigenesis/mgl/chart.h            # ExpandOptions::writtenGrid
src/mgl/chart_expand.cpp                   # no swing, late or looseness when writtenGrid
include/midigenesis/analysis/factory_extra.h, src/analysis/factory_extra.cpp
src/orchestration/factory_post.cpp         # extras + factory.bend_reset hold
tests/analysis/factory_extra_check.cpp     # bend, unisons, answers
tests/cli/factory_post.cmake               # extras recorded on the dev fixture
```
