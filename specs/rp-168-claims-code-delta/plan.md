# Implementation Plan: Claims-versus-code delta audit (RP-168)

**Branch**: research/paper | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

## Summary

Read origin/main fc24fa1b with `git show`/`git grep` only, re-check the 17 open or partly fixed mismatch items, scan
the 7 claim areas for new mismatches, and write one report, `docs/lab/eng-support/claims-code-delta.md`.

## Technical Context

**Language/Version**: Markdown report; git 2.x read-only commands (`git fetch`, `git show`, `git grep`, `git log`)
**Primary Dependencies**: none (no build, no binaries as evidence)
**Storage**: files in the research worktree
**Testing**: `python -I` check that every report row has a path:line and a state/severity (quickstart)
**Target Platform**: Windows, Git Bash with `MSYS_NO_PATHCONV=1`
**Project Type**: research audit (doc-only)
**Performance Goals**: n/a
**Constraints**: no network beyond `git fetch`; no provider calls; no edits outside the two allowed paths; no
product, scripts, tests or mismatch-list edits; research does not create MG ids
**Scale/Scope**: 17 items, 7 claim areas, top 10 findings

## Constitution Check

- Qt-free core, offline default, MIT, no attribution: not affected (no code change).
- Research primary sources: the evidence is the repository at a named commit; every claim cites path:line.
- No fabricated evidence: rows record only what `git show` returns; uncertain readings are marked.
Gate: PASS (pre- and post-design).

## Project Structure

```text
specs/rp-168-claims-code-delta/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
└── checklists/
docs/lab/eng-support/claims-code-delta.md   # the only product of the audit
```

**Structure Decision**: single report plus the feature folder.

## Report contract (in place of contracts/)

1. Header: audited commit (full 40-hex id), date, method, and the note that binaries were not used as evidence.
2. Part 1 table: `| # | Node | State | Evidence (path:line) | Remaining |`, one row per MismatchItem of the 17.
3. Part 2: one entry per finding, ordered by severity, with Claim, Code, Severity, Fix, Acceptance test; the first 10
   are the top 10.
4. Area coverage table: the 7 areas with their finding ids or "none".
5. Nothing in the report edits `docs/lab/round6/paper-code-mismatches.md`; the lead merges.
