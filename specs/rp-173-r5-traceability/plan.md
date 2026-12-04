# Implementation Plan: RP-173 Round 5 requirement-to-test traceability

**Branch**: `research/paper` (feature dir `specs/rp-173-r5-traceability`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-173-r5-traceability/spec.md`

## Summary

One deterministic stdlib Python helper (`docs/lab/eng-support/tools/rp173_trace.py`, run with `python -I`) reads the audited origin/main commit only through `git show`, `git ls-tree` and `git grep`. It extracts every FR/SC from the 32 Round 5 specs, attributes test files to features, classifies each requirement (direct, indirect, none) with evidence file:line, computes the source include graph and the CLI/MCP name coverage, assigns risk tiers by keyword rules, and writes `docs/lab/eng-support/rp173-data.json` plus a Markdown table section. The report `docs/lab/eng-support/r5-traceability.md` adds hand verification of at least 10 direct rows, a hand-reviewed top 10 and at least 5 proposed tests.

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I`
**Primary Dependencies**: git CLI (fetch, rev-parse, show, ls-tree, grep)
**Storage**: JSON and Markdown files under docs/lab/eng-support/
**Testing**: Re-run determinism check (two runs, identical JSON); hand verification of sampled rows
**Target Platform**: Windows, Git Bash
**Project Type**: Research audit (doc-only)
**Performance Goals**: Helper finishes in under 2 minutes
**Constraints**: No product, test, CMake, preset or scripts/ changes; no network except `git fetch`; no provider calls; no MG ids; no commits by the agent
**Scale/Scope**: 32 specs (about 500 requirements), about 1300 test files, about 900 source files

## Constitution Check

- Qt-free core and native build rules: not touched (no product change). PASS
- Offline default: only `git fetch`. PASS
- No fabricated evidence: every row carries file:line from the audited commit; heuristic limits stated; hand verification recorded. PASS
- Research does not implement: outputs limited to docs/lab/eng-support and specs/rp-173-*. PASS
- No AI attribution, MIT license preserved. PASS

Post-design re-check: PASS (design adds only a script and docs).

## Project Structure

### Documentation (this feature)

```text
specs/rp-173-r5-traceability/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/output-schema.md
└── checklists/requirements.md, audit.md
```

### Outputs

```text
docs/lab/eng-support/r5-traceability.md
docs/lab/eng-support/rp173-data.json
docs/lab/eng-support/tools/rp173_trace.py
```

**Structure Decision**: single helper script plus report, matching earlier eng-support features (RP-167, RP-170, RP-172).

## Complexity Tracking

None.
