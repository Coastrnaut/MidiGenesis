# Implementation Plan: A plan made from a finished song says that its engines are not run again (MG-2343)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

A test only: the statement in `docs/mgl/README.md` and the behaviour of `mgl::decompile` are checked together.

## Technical Context

Qt-free C++ core test. No product change, stored data or risk area: no research.md, data-model.md or contracts.

## Constitution Check

V (honest verification): not built or run yet; the log of the first green run is named when it exists. Others untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 to FR-003, SC-002 | `mgl.decompile.engines_stated` | `decompileEngines` in `tests/docs/reference_statements/reference_statements_check.cpp` |
| first plan given back with its engines | `mgl.decompile.plan_level_roundtrip` (MG-1398) | `tests/cli/mgl_plan_level_roundtrip.cmake` |

Not covered: a MIDI file as input (the tests of MG-158 do that).

## Project Structure

The check program came with MG-2067; registered in `tests/mgl/CMakeLists.txt`.
