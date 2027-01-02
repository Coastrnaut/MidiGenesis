# Implementation Plan: The genre statistics carry a licence notice (MG-4446)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

The notice named no terms for the Million Song Dataset; it now has the words "licence not stated by the source" (the
statistics file records none). A test compares notice, statistics file and package rules.

## Technical Context

One phrase in `docs/licenses/THIRD_PARTY_NOTICES.md` and a Qt-free C++ test. The statistics file stays byte-identical. No
risk area: no research.md, data-model.md or contracts.

## Constitution Check

V (honest verification): not built or run yet; the log of the first green run is named when it exists. Others untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 to FR-003, SC-002 | `docs.genre_statistics_notice` | `statistics` in `tests/docs/reference_statements/reference_statements_check.cpp` |
| FR-004 | same, on the texts of `cmake/MidiGenesisInstall.cmake` and `tools/repo_check/checks/check_package.cpp` | same |

Not covered: a real package is not built by this test; the package check does that before a release.

## Project Structure

The check program came with MG-2067; registered in `tests/mgl/CMakeLists.txt`, listed in `tests/gate_scope.cmake`.
