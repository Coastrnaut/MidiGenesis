# Implementation Plan: Kit paired checks and blind listening packet (MG-1045)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

KIT-04/05 in `mg_evidence`: `kit check` (product-side tuples, P, D_lock, E, round trip, faults), `kit compare`
(product vs oracle JSON), `kit paired` (exact paired report over all planned units) and `kit packet` (blind listening
folder, key outside, leak scan). Pipelined: implement after MG-1044.

## Technical Context

**Language/Version**: C++20, standard library only.

**Primary Dependencies**: mg_core `readSmf`/`writeSmf` (include/midigenesis/midi/smf.h) for the product import and
round trip; `mcnemarExact` and `signTest` (include/midigenesis/analysis/experiment_stats.h, the C++ port of the
stats methods; MG-1047 extends these); MG-1043 `mg.kit.order/1`; MG-1044 record reader.

**Storage**: outputs where named; packet folder and key file.

**Testing**: `tests/evidence/kit/verify.cmake` with hand-table fixtures (G01-G20, T1-T8 MIDI built by a small planted
generator script in CMake from hex event lists, so no product code writes the goldens) and planted packet pairs.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: CLI tool commands.

**Performance Goals**: none.

**Constraints**: no include of `tests/oracles/**` (FR-004, checked by a test that scans the sources); Qt-free;
network-free; deterministic.

**Scale/Scope**: about 1,100 lines of C++ in 4 files; about 40 fixtures.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | standard C++ | pass |
| II Offline, deterministic | seeded label order; exact integer arithmetic | pass |
| III Modular, safe | product and oracle kept apart; compare computes nothing | pass |
| IV MIDI correctness | product SMF import; round trip; PPQ scaling exact | pass |
| V Test-first evidence | hand goldens from rev10 tables | pass |
| VI Honest quality | all-attempt denominator; no invented responses; no aesthetic score | pass |
| VII Privacy | leak scan; key outside the listener folder | pass |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/kit/verify/check.cpp      kit check (tuples, lock set, P, D_lock, E, faults, round trip)
tools/evidence/kit/verify/compare.cpp    kit compare
tools/evidence/kit/verify/paired.cpp     kit paired
tools/evidence/kit/packet/packet.cpp     kit packet (copy, strip, order, index, answers, key, leak scan)
tests/evidence/kit/verify.cmake          modes check_g, check_t, roundtrip, compare, paired, faults, packet, boundary
tests/evidence/kit/verify/{g,t,paired,faults,packet}/  fixtures and expected.json
```

**Structure Decision**: folders `verify` and `packet` as the plan entry names; MG-1045 owns both.

## Test plan

| Test | Covers |
|---|---|
| `evidence.r8_kit_ver_check` | FR-001, FR-002, SC-001 (G table, T1-T8) |
| `evidence.r8_kit_ver_roundtrip` | FR-003, SC-001 |
| `evidence.r8_kit_ver_compare` | FR-005, SC-002 |
| `evidence.r8_kit_ver_paired` | FR-006, SC-003 |
| `evidence.r8_kit_ver_faults` | FR-007, SC-004 |
| `evidence.r8_kit_ver_packet` | FR-008, FR-009, FR-010, SC-005 |
| `evidence.r8_kit_ver_boundary` | FR-004 (no oracle include in tools/evidence/kit/verify) |

## Complexity Tracking

None.
