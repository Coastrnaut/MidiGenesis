# Implementation Plan: RP-190 400 USD study design to an H1-lockable text

**Branch**: `research/paper` (worktree, no new branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-190-400-usd-study-design/spec.md`

## Summary

Write `lock-readiness.md` in this spec folder: one record with seven sections, one per RP-190 acceptance item, each with
a verdict (MET, NOT MET, BLOCKED) and evidence, checked against design v6.6 at 0f22c0c34 (read-only, from the git blob):
(1) dispositions coverage (b140 F1-F20, b141 gaps 1-5 -> v6.5 section -> v6.6 section); (2) an independent `python -I`
arithmetic program written from the formulas (§13, §14, §23a F6, F4) with exact integers, its output and a
computed-vs-stated table at N = 3, plus the N = 4 values of Appendix Z; (3) the steer §8 value table with an empty ST
column; (4) L2/L3/L6 verbatim comparison against b136 and a blank-owner-cell count; (5) the 6 findings-backlog
placements (FB-071, 072, 073, 075, 076, 078), also appended as one dated section to `docs/lab/paper/findings-backlog.md`;
(6) the §23a byte rule dry hash (labelled "dry, not H1"); (7) ST PASS and RP-196 PASS shown BLOCKED. Any defect found in
v6.6 goes to `design-notes.md` (design and registration are not edited).

## Technical Context

**Language/Version**: Markdown; `python -I` (stdlib only, `fractions`/integers) run from the scratchpad; read-only git
(`git show`, `git cat-file blob`, `git log`); `sha256sum`
**Primary Dependencies**: design v6.6 blob at 0f22c0c34; v6.5 dispositions (f8ed5578f); v6.6 change list; b136 at
6ea69dd64; steer.md at 844e3741f §8; findings-backlog.md §11 (cb8aa9804)
**Storage**: spec folder files; one appended section in findings-backlog.md
**Testing**: quickstart.md checks (re-run program, grep counts, re-hash)
**Target Platform**: Windows 11 worktree (Git Bash)
**Project Type**: research documentation record
**Performance Goals**: none
**Constraints**: outcome-blind; holdout pruned and never opened; no edits to design v6.6, registration v3 or frozen
files; no commit; no money, no provider; research never fills the ST column
**Scale/Scope**: 25 disposition ids, about 12 money values, 8 steer values, 3 literals, 6 findings, 1 dry hash

## Constitution Check

- I-IV (toolchain, offline core, engines, MIDI): not touched (no src/, CMake, tests, builds). PASS
- V (evidence-backed): each verdict cites file:line, commit or program output; re-checkable via quickstart. PASS
- VI (no unsupported claims): reviews not yet given are BLOCKED, never claimed; the dry hash is labelled not H1. PASS
- VII (provenance): commits and blob ids cited; MIT untouched; no personal data. PASS
- Python rule: the arithmetic program is a short re-run recorded inside the record and executed from the scratchpad; no
  Python file is added to the repository. PASS
- Workflow: eight Spec Kit skills; research lead commits. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-190-400-usd-study-design/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── lock-readiness.md      # the deliverable (implement)
├── design-notes.md        # needed v6.6 changes, if any (implement)
├── checklists/
└── tasks.md
```

### Source Code (repository root)

No source change. One appended section: `docs/lab/paper/findings-backlog.md` (§12, RP-190 placements).

**Structure Decision**: spec-folder record (clarification 1), so the non-writer review's inputs stay untouched.

## Complexity Tracking

None.
