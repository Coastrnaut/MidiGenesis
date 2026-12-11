# Implementation Plan: RP-203 H1 registration package (draft only)

**Branch**: `research/paper` (worktree, no new branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-203-h1-registration-package/spec.md`

## Summary

Write `package-frontsheet.md` (H1 citation line with "<AT LOCK>", predecessor table with current states and sources,
L2/L3/L6 verbatim check in registration v3, one blank owner authority line, "0 registration and 0 USD") with a b141 §14
closure table, and `registration-notes.md` (changes v3 needs to become the package text). Inputs are read from git blobs
(v3 and v6.6 at 0f22c0c34, b141 at 57c7d1783, b136 at 6ea69dd64), the research ledger and the engineering pending
ledger on origin/round8/integ. Registration v3, design v6.6 and frozen files are not edited. The final package assembly
waits on RP-190's lock and the predecessors (blocked task).

## Technical Context

**Language/Version**: Markdown; read-only git (`git show`, `git grep`); `python -I` only for the literal string check
(scratchpad, not added to the repository)
**Primary Dependencies**: b151 v3, b141 §14, design v6.6, b136, RP-190 lock-readiness.md and design-notes.md, research
ledger, round8/integ pending ledger
**Storage**: two Markdown files in this spec folder
**Testing**: quickstart.md checks
**Target Platform**: Windows 11 worktree (Git Bash)
**Project Type**: research documentation record
**Performance Goals**: none
**Constraints**: outcome-blind; holdout pruned; no edits to v3, v6.6 or frozen files; no hashing, sealing, registering or
spending; no commit; other agents' uncommitted folders not read
**Scale/Scope**: 5 numbered gaps + 7 "not placed" items; 13 predecessor rows; 3 literals

## Constitution Check

- I-IV: not touched (no src/, CMake, tests, builds). PASS
- V (evidence-backed): each row cites a commit, ledger entry or line. PASS
- VI (no unsupported claims): no PASS without a record; H1 slot left "<AT LOCK>". PASS
- VII (provenance): blobs and commits cited; MIT untouched. PASS
- Spend and network rules: 0 registration, 0 USD, no provider. PASS
- Workflow: eight Spec Kit skills; research lead commits. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/rp-203-h1-registration-package/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── package-frontsheet.md     # deliverable
├── registration-notes.md     # deliverable
├── checklists/
└── tasks.md
```

No source change. **Structure Decision**: spec-folder deliverables (clarification 1).

## Complexity Tracking

None.
