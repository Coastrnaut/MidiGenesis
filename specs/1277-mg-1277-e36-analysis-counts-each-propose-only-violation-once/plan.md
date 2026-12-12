# Implementation Plan: E36 analysis counts each propose-only violation once

**Branch**: `feat/mg-1273-1281-evidence-arms` (ledger MG-1277) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1277-mg-1277-e36-analysis-counts-each-propose-only-violation-once/spec.md`

## Summary

The E36 entry analysis (`mg_evidence entry analyze --entry E36`) builds its propose-only cases in `casesOf`
(tools/evidence/entries/e36.cpp). It looks findings up by (role, step) while the probe names a finding's step
script + "." + step, so a real violation is counted twice. The fix looks each adversarial step row up first by
(role, script + "." + step), then by (role, step), consuming the matched finding; nothing else changes. Tests: two new
checks in `research.r6_e36` on planted run folders whose findings use dotted names.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_evidence_lib (tools/evidence), mg_core Json; no Qt
**Storage**: run folders (planted, built at test time under the build tree)
**Testing**: CTest `research.r6_e36` (tests/r6/e36/test_e36.cpp, `mg_core_tests r6_e36`)
**Target Platform**: Windows x64 of record; Linux/macOS CI build the same code
**Project Type**: CLI tool (`mg_evidence`)
**Performance Goals**: n/a (a few hundred cases)
**Constraints**: offline; no E36 rerun; no provider; never reads out/r6-holdout or real run output
**Scale/Scope**: one function (~15 lines) and one test file

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake only |
| II Local-first, offline, deterministic | Pass: pure analysis over planted files, no network |
| III Modular engines, safe integrations | Pass: no provider path touched |
| IV MIDI correctness | n/a |
| V Test-first, evidence-backed | Pass: E36-21 written first and shown failing on the old matching (planted failure), then green |
| VI Honest quality claims | Pass: fixes an overcount; recorded results are not recomputed |
| VII Provenance, privacy, licence | Pass: no data or content added |

Post-design re-check: unchanged (pass).

## Project Structure

```text
specs/1277-mg-1277-e36-analysis-counts-each-propose-only-violation-once/
  plan.md  research.md  data-model.md  quickstart.md  contracts/e36-matching.md  tasks.md
tools/evidence/entries/e36.cpp        # casesOf: dotted-then-bare lookup
tests/r6/e36/test_e36.cpp             # Case.dotted; checks E36-21, E36-22
```

**Structure Decision**: edit in place; no new files outside the spec folder.

## Complexity Tracking

None.
