# Implementation Plan: Every engine of a part, with its bars

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A small file in the plan language module reads and writes the record and joins it with the plan. The two plan operations that change engines update it; the overview shows it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new

**Testing**: CTest `core.engine_coverage`; written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: Qt-free core, offline

## Constitution Check

I Qt-free core: pass. II deterministic: pass, every choice follows from the seed. III modules: no new edge. V test first: each case has its counterexample: pass. VI honest results: pass.
VII privacy: no data leaves the machine: pass.

## Project Structure

```text
include/midigenesis/mgl/engine_coverage.h, src/mgl/engine_coverage.cpp   # record and list
src/mgl/transaction.cpp                                                   # changes of engine
src/mcp/tools/inspection_tools.cpp                                        # score.summary
tests/ai/boundary/free-text-fields.tsv                                    # engine names are data
tests/mgl/engine_coverage_check.cpp
```
