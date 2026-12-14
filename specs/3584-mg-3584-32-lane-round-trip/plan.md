# Implementation Plan: The 32-lane round trip

**Branch**: `feat/mg-3580-3584-lane-identity` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

One test section, `mg3584RoundTrip` in `tests/core_standalone/lanes_check.cpp` (CTest `core.lanes`), builds the 32-lane song of the Clarifications with `declareLanes`, then runs the eight steps with the MG-3580..3583 calls, checking IDs, names, empty lanes and locks after each step. No product code.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (lanes, score JSON, lock check, channel plan, SMF) | **Storage**: none (in memory) | **Testing**: written and compiled, not run | **Target Platform**: all three | **Project Type**: test | **Performance Goals**: under a second | **Constraints**: no product change; ReadLimits.maxTracks stays 256 (asserted) | **Scale/Scope**: about 120 lines

## Constitution Check

Qt-free test linking mg_core only: pass. Deterministic data: pass. No run claimed: pass. Rechecked after design: unchanged.

## Design

- `snapshotOf(song)`: the list of (id, name, empty, locked) per track, compared with the expected list after steps 1-6.
- Steps 7-8: for each port song, writeSmf/readSmf, then smfToComposition with keepEmptyLanes; concatenate tracks of ports 1..3 and compare names, emptiness and lane 10's bend (a PitchBend control with the same value at the same tick).
- Step 6 negative: 2 ports refused with `export.channels.needs_ports`.
- `midi::ReadLimits{}.maxTracks == 256`.

## Complexity Tracking

None.
