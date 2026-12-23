# Implementation Plan: Base plan feasibility check before sealing (MG-1873)

**Branch**: `feat/r7-g049-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

New `mg_evidence kit base-check --brief FILE` (tools/evidence/kit/ops/scoped/base_check.cpp, registered with the kit
commands). It reads one brief (or bare scoped object), compiles `base_plan` with `orch::wb::loadPlan(plan, 0)`
(never the brief seed), applies `lock_tracks` as the kit's compileBase does, validates the scope (tracks exist,
1 <= from_bar <= to_bar <= totalBars), then runs the remaining five checks of FR-002 and prints `mg.kit.base_check/1`
{schema, seed: 0, feasible, codes}. The by-construction checks plant one edit on a copy: the pitch of the first locked
note (lock comparison = `orch::wb::lockSnapshot` differs, or the locked notes' (track, start, duration, pitch) list
differs), and the pitch of the first note outside the scope (out-of-scope comparison = the list of notes not in scope
tracks or not starting in scope bars differs). A check that finds no note to plant on, or whose comparison does not
see the planted edit, gives its `*_vacuous` code.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_evidence, orch::wb (plan path), mg::Composition / TimeMap
**Storage**: reads one JSON file; writes nothing
**Testing**: `evidence.kit_base_check` (tests/evidence/kit/base_check.cmake, synthetic MGL bases only)
**Target Platform**: Windows x64 (Linux/macOS same tool)
**Project Type**: CLI tool
**Performance Goals**: one compile per base
**Constraints**: seed 0 only; codes only in the output; offline, 0 USD; the kit run path unchanged
**Scale/Scope**: about 150 lines plus one test script

## Constitution Check

- C++ tooling, Qt-free tool; offline; no provider. PASS
- New CLI command: interface index regenerated. PASS (noted in tasks)
- No note or plan text in the output (privacy of musical content in reports). PASS

## Project Structure

```text
tools/evidence/kit/ops/scoped/base_check.cpp    the check and its command
tools/evidence/kit/ops/scoped/scoped.h          declaration of baseCheckCommand()
tools/evidence/kit/kit_commands.cpp             registration (one line)
tools/evidence/CMakeLists.txt                   source list (one line)
tests/evidence/kit/base_check.cmake             the test (planted bases)
tests/evidence/CMakeLists.txt                   registration
```

## Complexity Tracking

None.
