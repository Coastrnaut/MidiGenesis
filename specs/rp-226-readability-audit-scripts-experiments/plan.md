# Implementation Plan: Readability audit of scripts/experiments (RP-226)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

One research file, `docs/lab/research-review-audit/rp-226-scripts-readability.md`: method and thresholds, a 53-row
per-file table, detail entries for every flagged file (line numbers, proposed change, equivalence test, retention
rule), and a hand-off note with ordered MG-1170 work packets. Findings come from a read-only syntax-tree scan of each
file plus a reading of each flagged site. Nothing under `scripts/` is edited.

## Technical Context

**Language/Version**: none committed (Markdown). The scan is a throwaway read-only script run with `python -I` from the
session scratch folder, never committed (the owner's Python rules allow no new repository Python here); its method is
described in words in the findings file so anyone can repeat it.
**Primary Dependencies**: `git ls-files scripts/experiments`; `scripts/experiments/README.md`;
`tests/governance/r7/thin_wrappers_retained.txt` (retention rules); CLAUDE.md Python exceptions; `src/cli/studio_*.cpp`
and `tools/evidence/` file names (to name existing commands)
**Storage**: one research file under `docs/lab/research-review-audit/`
**Testing**: quickstart counts (53 rows, line total 18,142) and fixed-string checks
**Target Platform**: repository documents only
**Project Type**: research audit (doc-only)
**Performance Goals**: none
**Constraints**: no edit to `scripts/`, `tools/`, `src/`, `tests/`; no build, binary, token, ctest or money; no commit
(the research lead commits); plain English, regex patterns described in words, not reproduced
**Scale/Scope**: 53 files, 18,142 lines at f0f2188cb

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build or binary. Pass |
| III | No provider call; 0 USD. Pass |
| Python rule (CLAUDE.md) | No Python added to the repository; proposals move logic to C++ or simplify retained Python. Pass |
| Workflow | Research changes no product code, tests, CMake or scripts; proposals go to engineering. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-226-readability-audit-scripts-experiments/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-226-scripts-readability.md   findings and hand-off note
```

**Structure Decision**: one findings file; the hand-off note is its last section so engineering gets one link.

## Complexity Tracking

None.
