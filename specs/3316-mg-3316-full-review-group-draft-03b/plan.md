# Implementation Plan: MG-3316 Key, tempo and metre findings staged as parse or realisation

**Branch**: `feat/r7-g096-studio-cli` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free function beside MG-1054's findings takes the brief's request, the plan header (as a second request) and
the song. Brief against plan gives parse-stage findings; MG-1054's actual-event checks run with the plan header as the
request and their violated key, tempo and metre findings become realisation-stage findings. Each property gets one label.

## Technical Context

**Language**: C++20 | **Dependencies**: analysis/findings (MG-1054), brief_adherence | **Testing**: `mg_core_tests
staged_findings_check` | **Constraints**: read-only, offline, Qt-free; MG-1054 output byte-identical (its files are
not edited) | **Scope**: 1 header, 1 source, 1 check

## Constitution Check

Qt-free core: PASS. No provider, no network: PASS. No schema literal, CLI command or MCP tool: PASS (no interface
index change). Amends a passed feature by addition only, its spec folder untouched: PASS.

## Project Structure

```text
include/midigenesis/analysis/staged_findings.h
src/analysis/staged_findings.cpp          (globbed: reconfigure)
tests/core_standalone/staged_findings_check.cpp
tests/core/CMakeLists.txt                 backlog.mg3316.ac01_parse_stage, .ac02_realisation_stage, .ac03_coincidental_default
```

## Complexity Tracking

None.
