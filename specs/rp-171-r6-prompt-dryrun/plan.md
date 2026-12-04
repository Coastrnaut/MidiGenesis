# Implementation Plan: Round 6 prompt dry-run (RP-171)

**Branch**: `research/paper` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-171-r6-prompt-dryrun/spec.md`

## Summary

Walk six sampled sections of docs/lab/round6/prompts.md as the engineering agent would (Step 0 to S8 on paper), check every named artefact against origin/main and the predecessor closure, record findings (research.md F1..F17, status.md), fix each in the generator tables, finalize steps or shared text, re-render with build_proposal.py, and add a validator check for each template-wide finding.

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I`
**Primary Dependencies**: none (git for origin/main lookups)
**Storage**: generator sources under docs/lab/round6/tools/; rendered files in docs/lab/round6/
**Testing**: `python -I docs/lab/round6/tools/validate_round6.py` (0 errors); targeted greps of the re-render
**Target Platform**: Windows, Git Bash
**Project Type**: research tooling (doc generator)
**Performance Goals**: n/a
**Constraints**: no src/, CMake, presets, tests or scripts/ edits; no MG ids; no commits; no provider or network calls beyond `git fetch`
**Scale/Scope**: 6 sampled sections, 178 features before the fix

## Constitution Check

- Qt-free core: untouched (no product change). PASS
- Offline default: no provider call. PASS
- No attribution: none written. PASS
- Spec Kit workflow: all eight skills run. PASS
- Research does not implement: only generator and spec files change. PASS

## Design

1. Baseline: `git fetch`; artefact lookups with `git ls-tree -r origin/main`, `git show origin/main:<path>`, `git merge-base --is-ancestor`.
2. Closure: predecessor closure from ledger-proposal.json; compare with every R6 id each section consumes.
3. Fixes (see research.md for the full finding list):
   - shared text (r6_features.py constants, build_proposal.py preamble and prompt templates) for template-wide findings;
   - F() tables in r6_features.py and blocks/*.py for feature-specific findings;
   - a new finalize step in build_proposal.py that adds fixture-producer edges;
   - one new feature R6-246 (prompt key-parser merge) in blocks/a10_recorded_llm.py.
4. Validator: new checks in validate_round6.py for F4, F5, F12, F13, F14 and the consistency checks for F1/F2.
5. Re-render, validate, record counts and `git status --short` in status.md.

## Project Structure

```text
specs/rp-171-r6-prompt-dryrun/   spec.md plan.md research.md data-model.md quickstart.md tasks.md status.md checklists/
docs/lab/round6/tools/           r6_features.py build_proposal.py validate_round6.py blocks/*.py (edited)
docs/lab/round6/                 prompts.md round6-plan.md experiments-r6.md ledger-proposal.json (re-rendered)
```

## Assumptions

- origin/main at fetch time (fc24fa1b) is the baseline.
- The tempo-parser branch (fix/r5-prompt-tempo-parser, 16d16a5c) is red phase only (failing tests, no implementation), so the documented default is `excluded`; R6-246 records it.
- New features take the next free R6 number (R6-246).
- Batches are recomputed by the generator; changed counts are reported, not hand-tuned.

## Known issues

- Dry-run is on paper: no sampled feature is executed, so runtime defects (for example MSVC build time of the three evidence trees) are not measured.
