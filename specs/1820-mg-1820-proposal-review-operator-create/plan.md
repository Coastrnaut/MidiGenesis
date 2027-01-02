# Implementation Plan: A lab preset ships only after the owner's review (MG-1820)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

`promoteCandidates` already refuses a promotion without reviewer and note (MG-255), but accepts any reviewer. A guard over the
product's files asks for the owner.

## Technical Context

One more mode of the test program `lab_tool` (Qt-free C++). No product change, stored data or risk area: no research.md,
data-model.md or contracts.

## Constitution Check

V (honest verification): not built or run yet; the log of the first green run is named when it exists. Others untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 to FR-003, SC-002 | `backlog.cap_0319.ac01_ship_promoted_lab_preset_after_owner` | `shipProblem`, `cmdShipGuard` in `tests/tools/lab_tool.cpp`; folders resources, src, include, cmake, plugins |
| no promotion without review | `catalog.discovery_lab_negative` (MG-255) | same program |

Not covered: see the last two assumptions of the spec.

## Project Structure

Registered in `tests/catalog/CMakeLists.txt`.
