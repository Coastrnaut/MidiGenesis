# Implementation Plan: RP-196 50 red-team lines with v6 text and a non-writer PASS

**Branch**: `research/paper` (worktree, no new branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Build one closure table, `docs/lab/research-review-audit/rp196-redteam-50-lines.md`: 50 rows (b103 §3.1 list) and a
13-row annex (b140 F1-F13). Values come read-only from: b101 (severities), b82/b89 (inherited rows), b103 §3.1-3.2
(dispositions, closure evidence, reviewers), design v6 §24 (row -> sections -> change, 2cdff825d), design v6.6
(0f22c0c34; `[v6: id]` tags give the current sections; §25 gives groups), b105 part-1-v6-changes.md (owed items A-D),
part-1-v6.5-dispositions.md and part-1-v6.6-changes.md (b140 annex). A small throwaway helper in the scratchpad (not
committed) maps ids to tag sections; the table itself is written by hand from its output. PASS columns stay empty. b110/b114 ids (RT-*, N*, ST-*) are not rows
here; they are named in the counts only (spec Clarifications). Recounts are logged in status.md.

## Technical Context

**Language/Version**: Markdown; read-only `git show`; one scratchpad helper run with `python -I` (not committed)
**Primary Dependencies**: the files above at their commits
**Storage**: one tracked Markdown table + this spec folder
**Testing**: quickstart.md recounts (rows, dispositions, groups, empty PASS cells)
**Target Platform**: Windows 11 worktree
**Project Type**: research review table
**Constraints**: outcome-blind; holdout pruned; no design/disposition/frozen file edited; author fills no PASS
**Scale/Scope**: 50 + 13 rows

## Constitution Check

- I-IV: no product code, build or MIDI change. PASS
- V (evidence): every cell cites a file and commit; counts re-computable. PASS
- VI (no unsupported claims): no PASS claimed; open counts stated. PASS
- VII (provenance): commits cited; no personal data. PASS
- Workflow: eight skills; research lead commits. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/rp-196-50-red-team-lines/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md, handoff-rp190.md (if needed)
└── checklists/ (requirements.md, table.md)
docs/lab/research-review-audit/rp196-redteam-50-lines.md   (new)
```

No contracts/: no interface.

## Complexity Tracking

None.
