# Implementation Plan: Remove rounds 1 - inventory and frozen allow-list (RP-233)

**Branch**: `research/paper` (worktree, no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-233-remove-rounds-1-inventory/spec.md`

## Summary

Using RP-189's file list and classes, list every whole-word round-term match (text lines and paths) in the in-scope
files, classify each as live, kept or other-meaning with one reason (order fixed in the spec), write an allow-list for
engineering's B25/B27 check, and document one recount command that uses only a plain word list. Nothing is renamed,
reworded, moved or deleted.

## Technical Context

**Language/Version**: Markdown, plain-text word list and tab-separated outputs. Matches come from `git grep` with fixed
words (`-w -i -F -f terms.txt`); classification is done once by a throw-away helper kept outside the repository
(scratchpad, not committed; no new Python in the repo). Every classification rule is written in plain English in the
README, in the order the helper applies it.
**Primary Dependencies**: git; RP-189 `inventory.tsv` and `registration-paths.txt`; a9 §2.1.
**Storage**: `docs/lab/research-review-audit/rp-233/` (terms.txt, inventory.tsv, allow-list.tsv, README.md).
**Testing**: quickstart.md recount and coverage checks.
**Target Platform**: Windows 11 research worktree (Git Bash).
**Project Type**: research inventory.
**Performance Goals**: none.
**Constraints**: holdout pathspec exclusion on every command; repath.cpp and frozen.json read only; no build, binary,
token, ctest, provider call; rulings-2026-12-10.md and run outputs not read (their lines are counted by `git grep` as
matches only, never opened for content beyond the matched line - see research.md D5).
**Scale/Scope**: about 1,400 files; tens of thousands of match lines.

## Constitution Check

- V (evidence-backed): recount reproducible on a named commit. PASS.
- VI (honest): differences from the allocation baseline explained, not forced. PASS.
- Registration rule (owner 2026-12-07): read only. PASS.
Post-design: unchanged.

## Project Structure

```text
specs/rp-233-remove-rounds-1-inventory/  spec, plan, research, data-model, quickstart, tasks, contracts/allow-list.md, checklists/
docs/lab/research-review-audit/rp-233/   terms.txt, inventory.tsv, allow-list.tsv, README.md
```

No source, test, tool or script file is touched.

## Complexity Tracking

None.
