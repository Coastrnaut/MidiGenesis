# Implementation Plan: RP-170 Golden and fixture churn study

**Branch**: `research/paper` (feature dir `specs/rp-170-golden-churn`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-170-golden-churn/spec.md`

## Summary

Mine origin/main history with one deterministic stdlib Python script that classifies fixture-class files, counts re-pin events, attributes triggers, measures line churn, branch re-pin fractions and post-failed-gate re-pins, and emits JSON. Read the owning tests of the top 10 churners by hand, classify their assertion kind, and write the report `docs/lab/eng-support/golden-churn.md` with a time-cost estimate, at least four proposals with acceptance criteria and a keep-exact list.

## Technical Context

**Language/Version**: Python 3 (stdlib only), run with `python -I`
**Primary Dependencies**: `git` CLI via subprocess (read-only: `log`, `show`, `rev-list`)
**Storage**: JSON written to `out/rp170/golden-churn.json` (gitignored) or stdout
**Testing**: determinism self-check (two runs, byte-identical), three manual `git show --stat` spot checks, `ctest --preset windows-msvc-release -R "^(governance|docs)\."` only if a build tree exists (doc-only feature, no native build)
**Target Platform**: Windows 11 developer checkout
**Project Type**: research measurement script + markdown report
**Performance Goals**: full run under 2 minutes on ~1900 commits
**Constraints**: no product code, tests, CMake or scripts/ changes; no network; no provider calls; outputs only in the three allowed locations
**Scale/Scope**: 1924 commits on origin/main, about 4 dozen merges per round

## Constitution Check

- Qt-free core / modular engines: not touched (no src/ change). PASS
- Offline default: script runs git locally only, no network. PASS
- Determinism (Principle II): script output is sorted and timestamp-free so reruns are byte-identical. PASS
- MIT license, no copied music: not affected. PASS
- Research boundary (CLAUDE.md research section): proposals only, no MG ids, no implementation. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-170-golden-churn/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/output-schema.md
├── checklists/
├── tasks.md
└── status.md
```

### Source Code (repository root)

```text
docs/lab/eng-support/
├── golden-churn.md                 # report
└── tools/rp170_golden_churn.py     # measuring script
```

**Structure Decision**: single script plus report; no product tree changes.

## Complexity Tracking

None.
