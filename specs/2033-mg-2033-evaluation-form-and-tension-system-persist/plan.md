# Implementation Plan: Other sections keep their planned engine (MG-2033)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

The revision role writes bars again with the plan's engines; the record by bars came with MG-2232. The role's tests had one
engine per track only. This feature adds a song with two.

## Technical Context

One slot in an existing Qt test. No product change, stored data or risk area: no research.md, data-model.md or contracts.

## Constitution Check

V (honest verification): not built or run yet; the log of the first green run is named when it exists. Others untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-002 | `backlog.cap_0451.ac01_keep_planned_engine_outside_regenera` | `otherSectionsKeepTheirEngine` in `tests/unit/test_orch_revision.cpp` (one change per track) |
| FR-003 | same | the candidates of `proposeRevisions`, as many as there are |
| SC-002 | same | `setEngineBars` with one span for all bars |

Not covered: how many changes the role proposes for this song; it may be none, then only the two direct changes count.

## Project Structure

Registered in `tests/qt/CMakeLists.txt`.
