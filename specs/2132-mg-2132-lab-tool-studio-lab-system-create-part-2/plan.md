# Implementation Plan: Role-guarded, diverse lab shortlist

**Branch**: `feat/g-lab-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

In `runLabCycle` (src/generators/discovery_lab.cpp): give drum-role candidates a rank class (`drum_fill` by strategy id,
else `drum_groove`), run the existing MG-274 ranking once per class, draw the shortlist by interleaving the class
rankings by rank with a new same-strategy-equal-values rule beside the MG-1232 near-duplicate rule, and collect dead
zones (same strategy, role, seed and fingerprint, different parameters). Report JSON gains `rankClass` per candidate and
`deadZones` only when present, and Markdown a dead-zone section only when present, so one-class cycles stay
byte-identical. A new `lab_tool role-guard ROOT` check runs the committed drum cycles and three planted reports.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core generators (discovery_lab), analysis ranking
**Storage**: committed cycle fixtures tests/fixtures/lab/cycles/*/report.json|md (re-recorded where they change)
**Testing**: `backlog.cap_0510b.ac01_role_guarded_diverse_shortlist` (mg_core_tests lab_tool role-guard), plus
catalog.discovery_lab, catalog.discovery_lab_negative, catalog.lab_no_effect, catalog.lab_shortlist_classes
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: core library + test tool
**Performance Goals**: unchanged cycle time
**Constraints**: Qt-free; no metric or CHART change; one-class cycles byte-identical
**Scale/Scope**: one source file, its header (two fields), lab_tool, fixtures

## Constitution Check

- II deterministic core: ranking and ordering are deterministic (rank, class order, enumeration order). PASS
- V proportionate verification: three planted reports. PASS
- Fixture hashes change only by explicit re-recording, listed in the commit. PASS

## Project Structure

```text
include/midigenesis/generators/discovery_lab.h   # LabCandidate::rankClass, LabReport::deadZones
src/generators/discovery_lab.cpp                 # classes, per-class ranking, shortlist rules, dead zones, JSON/MD
tests/tools/lab_tool.cpp                         # role-guard check and planted reports
tests/catalog/CMakeLists.txt                     # test registration
tests/fixtures/lab/cycles/*/report.{json,md}     # re-recorded where changed
```

## Complexity Tracking

None.
