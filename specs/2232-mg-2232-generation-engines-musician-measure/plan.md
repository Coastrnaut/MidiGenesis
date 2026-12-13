# Implementation Plan: Every engine of a part, with its bars

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A small file in `core` reads and writes the record; one in the plan language module joins it with the plan. The two plan operations that change engines update it, and so does the regeneration of bars,
which does not know the plan: it writes only its own bars, and the plan counts for the others. The overview shows the list.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new

**Testing**: CTest `core.engine_coverage`; written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: Qt-free core, offline

## Constitution Check

I Qt-free core: pass. II deterministic: pass, every choice follows from the seed. III modules: no new edge. V test first: each case has its counterexample: pass. VI honest results: pass.
VII privacy: no data leaves the machine: pass.

**Constitution Check, again with `/speckit-plan` on 2026-12-13, after the corrections:** I same code on all platforms, Qt only in the window: pass. II offline, same seed and same input give the same result: pass. III the record moved down to `core`, because the regeneration may not depend on the plan language: pass. IV no note changes: pass. V tests were written with a counterexample for each rule, not run in this phase: pass so far, proof at the final test run. VI no list is shown when it could be wrong: pass. VII no data leaves the machine, no new source: pass.

## Project Structure

```text
include/midigenesis/core/engine_record.h, src/core/engine_record.cpp       # record
include/midigenesis/mgl/engine_coverage.h, src/mgl/engine_coverage.cpp   # record and plan together, list
src/generators/edit.cpp, src/orchestration/variants/variant_jobs.cpp, src/workspace/stale_edit.cpp   # regenerated bars, variants, edits placed again
src/arrange/track_ops.cpp                                                 # a removed part
src/mgl/transaction.cpp                                                   # changes of engine
src/mcp/tools/inspection_tools.cpp                                        # score.summary
tests/ai/boundary/free-text-fields.tsv                                    # engine names are data
tests/mgl/engine_coverage_check.cpp
```
