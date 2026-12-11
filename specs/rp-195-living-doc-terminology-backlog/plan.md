# Implementation Plan: Living-doc terminology - backlog and feature, not round (RP-195)

**Branch**: `research/paper` (worktree, no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-195-living-doc-terminology-backlog/spec.md`

## Summary

Find the editable files (spec Terms: RP-189 class and owner, RP-233 allow-list, registration list, RP-223 wave-1 list,
live rows in the RP-233 inventory), read each live round word in today's text, decide planning use or kept use, replace
planning uses with backlog words inside the same line, and write the wave record with per-file counts. No file is renamed,
moved or deleted; nothing is committed by this feature.

## Technical Context

**Language/Version**: Markdown only. Selection uses `awk` joins of the two TSV inventories; edits are exact in-line
replacements (no added or removed lines).
**Primary Dependencies**: RP-189 `inventory.tsv`, `registration-paths.txt`; RP-233 `allow-list.tsv` and the full
`out/rp-233/inventory.tsv`; `rp-223/wave-1.txt`; b103 part 3.
**Storage**: edits in place in the editable files; record at `docs/lab/research-review-audit/rp-235/wave-1-record.md`.
**Testing**: quickstart.md checks (line counts, `git diff --numstat`, `git status --short`, FB id list).
**Target Platform**: Windows 11 research worktree (Git Bash).
**Project Type**: research documentation wave.
**Performance Goals**: none.
**Constraints**: holdout excluded from every command; no build, binary, token, ctest or provider call; never read
`rulings-2026-12-10.md`, cells.jsonl or run outputs; never edit any NEVER-edit path of the brief; another agent (RP-224
plain-English pass, RP-223 merges) may edit some of the same files, so each file is re-read right before its edit and
edited by exact replacement only.
**Scale/Scope**: 41 candidate files with 784 live rows at the walk commit (439 of them `r6` ids or paths, kept).

## Constitution Check

- VI (honest, no unsupported claims): wording only; no number, claim or limitation changes. PASS.
- VII (provenance): every date, id, hash and path string kept. PASS.
- Registration rule (owner 2026-12-07) and frozen records: not touched. PASS.
Post-design: unchanged.

## Project Structure

```text
specs/rp-195-living-doc-terminology-backlog/  spec, plan, research, data-model, quickstart, tasks, checklists/
docs/lab/research-review-audit/rp-235/        wave-1-record.md (new)
<editable files>                              in-line wording edits only
```

No source, test, tool, script, CMake or Python file is touched.

## Complexity Tracking

None.
