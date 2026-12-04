# Implementation Plan: RP-172 Python check profile

**Branch**: research/paper (no new branch) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-172-python-check-profile/spec.md`

## Summary

Time and profile the 21 slow Python/CMake checks named in FR-001 in the research worktree, read 2-3 failed windows-ci
logs for governance.owner_scripts, and write docs/lab/eng-support/python-check-profile.md with one finding per check
(time, root cause with measured evidence, fix with script and function, saving, acceptance test) and a total saving.
Tools: `rp172_run.py` (exact CTest command lines, plain timing, below-normal priority, at most 2 at once),
`rp172_trace.py` (cProfile plus an audit hook in process), `rp172_hygiene_probe.py` (counts what the cmake -P hygiene
globs visit) and `rp172_report.py` (top cumulative functions and the summary table from the .prof/.trace.json files).

## Technical Context

**Language/Version**: Python 3.12 (stdlib only: cProfile, pstats, sys.addaudithook, subprocess), CMake for the hygiene check
**Primary Dependencies**: none beyond the stdlib; `gh` CLI read-only for CI logs
**Storage**: scratch under out/eng-support/rp172/ (gitignored); report under docs/lab/eng-support/
**Testing**: tools re-run deterministically on the same tree; report numbers traced to scratch files
**Target Platform**: Windows 11 x64, research worktree
**Project Type**: research measurement (docs plus helper scripts)
**Performance Goals**: full measurement run under 60 min at 2 jobs
**Constraints**: below-normal priority, at most 2 concurrent checks, no writes outside the allowed outputs, no network except read-only `gh run list/view`
**Scale/Scope**: 21 checks, 2-3 CI runs

## Constitution Check

- I Native Windows toolchain: measurement only, runs on the native toolchain. PASS.
- II Local-first/offline: no provider calls; only read-only `gh` reads of CI logs, authorised by the brief. PASS.
- V Evidence-backed: every number cites a scratch file or log; skipped cases are labelled. PASS.
- VI Honest quality: times measured under possible contention are labelled; savings are projections, labelled as such. PASS.
- VII Provenance/privacy: no secrets read (claude-api.txt and openalex_key not opened); CI log quotes are short. PASS.
- Research boundary (CLAUDE.md research section): no src/, CMake, presets, tests, scripts/ or MG ids touched. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-172-python-check-profile/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/doc-sections.md
└── checklists/requirements.md, checklists/research.md
```

### Source Code (research outputs)

```text
docs/lab/eng-support/
├── python-check-profile.md
└── tools/rp172_run.py, rp172_trace.py, rp172_hygiene_probe.py, rp172_report.py
out/eng-support/rp172/      # .prof, .trace.json, .plain.log, plain.json, ci/*.log (gitignored)
```

**Structure Decision**: follow the RP-166 eng-support layout.

## Complexity Tracking

No violations.
