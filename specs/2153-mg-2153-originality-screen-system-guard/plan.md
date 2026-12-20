# Implementation Plan: Reference guard for runs (Q9 9a and 9b)

**Branch**: `feat/g-originality-perf` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core module `include/midigenesis/analysis/reference_guard.h` + `src/analysis/reference_guard.cpp` with three
entry points: `initialStateCheck` (9a), `injectionScan` (9b plus title and fact search) and `runGuard` (AC-2: 9a, 9b
and the overlap alarm from the shipped `originalityScreenJson`). Reports use schema `midigenesis.reference_guard/1`.
Planted core tests `backlog.cap_0521.ac01_q9_rule_initial_state_and_injection` and
`backlog.cap_0521.ac02_run_guard_empty_state_no_reference` (tests/analysis/reference_guard_check.cpp).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (score, json, project sha256Hex, originality_screen)

**Storage**: none (in-memory inputs)

**Testing**: CTest core program `reference_guard_check` (two modes, one per AC)

**Target Platform**: all three platforms; Windows for records

**Project Type**: library (core analysis)

**Performance Goals**: linear in content size per reference window set (hash sets of 16-note windows and 64-byte windows)

**Constraints**: Qt-free, offline, deterministic; words "original" and "clearance" never in reports

**Scale/Scope**: one header, one source, one test, two registrations, two dropped-list rows

## Constitution Check

- I Native: C++. PASS. II Offline: no network. PASS. III Integrations: none. PASS. IV MIDI: read-only. PASS.
- V Verification: planted positives and negatives per reason. PASS. VI Honest claims: no "original"/clearance wording. PASS.
- VII Provenance: synthetic planted references only; no sealed or external data. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/analysis/reference_guard.h
src/analysis/reference_guard.cpp
tests/analysis/reference_guard_check.cpp
tests/analysis/CMakeLists.txt
tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
