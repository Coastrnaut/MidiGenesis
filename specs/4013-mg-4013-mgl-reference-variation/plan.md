# Implementation Plan: The plan language reference says what VARIATION does (MG-4013)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

A test only. The wrong line went with an earlier commit (706d3348a2 by the ledger's note); nothing kept it from coming back.

## Technical Context

Qt-free C++ core test. No product change, stored data or risk area: no research.md, data-model.md or contracts.

## Constitution Check

V (honest verification): not built or run yet; the log of the first green run is named when it exists. Others untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 to FR-004, SC-001, SC-002 | `docs.mgl_reference_directives` | `directives` in `tests/docs/reference_statements/reference_statements_check.cpp` |

Texts read: `docs/mgl/README.md`, `docs/mgl/grammar.md`, `mgl::modelReference()`, `mgl::modelReferenceLintClean()`.
Not covered: older model references that are kept for old prompts.

## Project Structure

The check program came with MG-2067; registered in `tests/mgl/CMakeLists.txt`, listed in `tests/gate_scope.cmake`.
