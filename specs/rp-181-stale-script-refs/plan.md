# Implementation Plan: Stale script instructions in research-owned docs (RP-181)

**Branch**: research/paper (spec dir `specs/rp-181-stale-script-refs`) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-181-stale-script-refs/spec.md`

## Summary

Classify each of the 1086 lines on engineering's scan list (research-owned files under `docs/lab`, outside
`docs/lab/engineering`) as history, updated, noted, protected or gone; edit only run-instructions, replacing a deleted
script with its successor (drop-in) or adding a dated note (not drop-in); and write a report with per-file counts.

## Technical Context

**Language/Version**: Markdown documents; a one-off offline pre-classifier run with `python -I` from the gitignored
`out/rp181/` folder (not committed: the owner's C++-first rule keeps new Python tooling out of the repository; this is a
research measuring script for one run).
**Primary Dependencies**: engineering's scan list `out/rp181/docs-lab-stale-refs-research.txt`; the rename map
`docs/lab/process/cpp-tooling-renames.md`; parity records `tests/repo_check/parity/*.json` and feature specs on main.
**Storage**: `out/rp181/decisions.json` (working data, gitignored); report `docs/lab/process/stale-script-refs-rp181.md`.
**Testing**: per-class byte checks against `git show HEAD:<file>` for history/protected lines; `ctest --preset
windows-msvc-release -R "^(governance|docs)\." -j 8` (a Release build exists in this worktree).
**Target Platform**: repository documents.
**Project Type**: documentation cleanup (research-owned).
**Performance Goals**: n/a.
**Constraints**: no product changes; no edits to the manuscript, `docs/lab/paper/evidence/literature/`, result files, fixtures, JSON
data, `docs/lab/engineering/`, or tool behaviour; quotes under 15 words; no attribution lines.
**Scale/Scope**: 1086 lines, about 100 files, 204 script names.

## Constitution Check

- Research never implements product changes: met (documents only; no src/, CMake, presets, tests or MG ids).
- C++-first tooling (owner 2026-12-04): met; the pre-classifier is a one-off research script kept out of the repo.
- Preserve historical records and evidence: met by FR-004 (history byte-identical).
- No attribution, no destructive git, commit per task: met by the task plan.

Post-design re-check: unchanged, no violations.

## Project Structure

```text
specs/rp-181-stale-script-refs/   spec, plan, research, data-model, contracts/decisions.md, quickstart, tasks, status
out/rp181/                        scan list, rp181_classify.py, decisions.json (gitignored)
docs/lab/process/stale-script-refs-rp181.md   report (committed)
docs/lab/** (research-owned)       edited instruction lines only
```

**Structure Decision**: one report under `docs/lab/process/`, next to the rename map it extends.

## Phases

- Phase 0 (research.md): classification rule, successor sources, protected set.
- Phase 1 (data-model.md, contracts/decisions.md, quickstart.md): decision record, report format, checks.
- Phase 2 (tasks.md): pre-classify, review and edit by file group (parallel agents on disjoint files), report, checks.
