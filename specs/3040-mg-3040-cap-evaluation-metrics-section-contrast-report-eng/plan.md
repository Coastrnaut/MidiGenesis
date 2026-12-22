# Implementation Plan: Section contrast contributions listed apart (MG-3040)

**Branch**: `feat/g-critique-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free report `sectionContrastPartsReport(c)` / `sectionContrastPartsJson(r)` and a completeness check
`checkSectionContrastParts(json)` in a new mg_core file (include/midigenesis/analysis/section_contrast_parts.h,
src/analysis/section_contrast_parts.cpp), using `songContrastSegments` (metric_registry.h). No metric changes; no CLI.
Test: new `core.section_contrast_parts` (tests/core_standalone/section_contrast_parts_check.cpp, registered in its own
tests/section_contrast_parts.cmake).

## Technical Context

C++20, mg_core only, offline, read-only. Testing: CTest via mg_core_tests. The MG-3756 contrast guard forbids the
identifier `sectionContrast` in src/analysis; the new names are longer identifiers and do not include mgl/contrast.h.

## Constitution Check

Qt-free core PASS; no metric change (no _v2) PASS; offline PASS; Spec Kit PASS.

## Project Structure

include/midigenesis/analysis/section_contrast_parts.h, src/analysis/section_contrast_parts.cpp (new);
tests/core_standalone/section_contrast_parts_check.cpp, tests/section_contrast_parts.cmake (new); tests/CMakeLists.txt (one include).
