# Implementation Plan: Add one part to a song

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One core file writes new parts and alternatives; one studio command file stores the result as a candidate with the existing workbench function and lists it with the existing proposals.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new

**Testing**: CTest `core.part_proposals`; written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: Qt-free core, offline

## Constitution Check

I Qt-free core: pass. II deterministic: pass, every choice follows from the seed. III modules: no new edge. V test first: each case has its counterexample: pass. VI honest results: pass.
VII privacy: no data leaves the machine: pass.

**Constitution Check, again with `/speckit-plan` on 2026-12-13, after the corrections:** I same code on all platforms, Qt only in the window: pass. II offline, same seed and same input give the same result: pass. III no new edge between modules: pass. IV notes stay in the range of the role and end with their section: pass. V tests were written with a counterexample for each rule, not run in this phase: pass so far, proof at the final test run. VI a replacement engine and left-out notes are named: pass. VII no data leaves the machine, no new source: pass.

## Project Structure

```text
include/midigenesis/arrange/part_proposals.h, src/arrange/part_proposals.cpp   # core
src/cli/studio/studio_part.cpp                                                        # studio part add
src/cli/studio/studio_commands.cpp, studio_core.h, studio_core.cpp                                     # registration
tests/core_standalone/part_proposals_check.cpp
```
