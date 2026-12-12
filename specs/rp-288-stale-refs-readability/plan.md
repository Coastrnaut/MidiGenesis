# Implementation Plan: Stale references and readable research code and docs (cleanup lane D)

**Branch**: `research/clean-d` (local only) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One docs-only research lane for eight ledger items. It fixes stale paths in living research docs, verifies that commit
ids in research frozen text resolve, makes small readability fixes to one eligible research script with a byte-for-byte
before and after check, and writes three tables for others to act on: engineering asks (RP-226 and anything outside
research paths), a recounted history move list (RP-330) and a song index proposal for the offline evidence folders
(RP-708). Nothing is moved, built or pushed.

## Technical Context

**Language/Version**: Markdown and TSV outputs; checks with throwaway scratch scripts run with `python -I` (standard
library), never committed; the one edited research script stays standard library.
**Primary Dependencies**: git (read-only queries against `origin/main` 6ffe60140 and the local object store).
**Storage**: tracked files under `docs/lab/research-review-audit/lane-d/` and this spec folder.
**Testing**: before and after runs of the edited script compared byte for byte; `git diff` of protected paths empty.
**Target Platform**: Windows worktree `C:/GIT/MidiGenesis/.claude/worktrees/cl-d`.
**Project Type**: documentation and research records.
**Performance Goals**: none.
**Constraints**: no builds, build tokens, binaries, sub-agents, paid calls or pushes; never open, list or search a path
holding "holdout"; protected files listed in the brief are never edited; new text avoids the word for numbered plan
cycles.
**Scale/Scope**: about 1,100 research `.md` files scanned; 110 research `.py` files in the RP-225 census; 539 records in
the RP-237 move table; 12 offline evidence folders holding `.mid` files without an index.

## Constitution Check

| Principle | How this lane meets it |
|---|---|
| I. Native toolchains | No build; nothing platform-specific added. |
| II. Offline, deterministic | No network; the read of the private results repo is local and read-only. |
| III. Modular engines | No product code touched. |
| IV. Verified MIDI | No MIDI read or written; RP-708 counts files and paths only. |
| V. Evidence-backed delivery | Every fix has a before/after check; every ask has an acceptance test. |
| VI. No unsupported claims | Proposed statuses cite the evidence file; nothing claimed beyond what was checked. |
| VII. Provenance | Records and frozen files stay byte-identical; dated notes instead of rewrites. |

Gate: pass (no violations).

## Project Structure

```text
specs/rp-288-stale-refs-readability/     spec, plan, research, data-model, quickstart, tasks, checklists, status
docs/lab/research-review-audit/lane-d/
  README.md                 what each table is and the counts in words
  stale-refs.tsv            stale references in living docs and their class and action (RP-288)
  commit-ids.md             resolution check of commit ids in research frozen text (RP-291)
  python-readability.md     research script findings, the edit made and its equivalence check (RP-225, RP-325, RP-326)
  engineering-asks.md       asks with file:line, change and acceptance (RP-226, RP-325, RP-291, others)
  experiments-readability.tsv  per-file findings for scripts/experiments (RP-226)
  history-move-list.tsv     recounted move list with readers (RP-330)
  offline-song-index.md     proposed index layout and list for the offline folders (RP-708)
docs/lab/reference/**, docs/lab/pipeline-map.md      stale path fixes (living docs)
docs/lab/research-review-audit/agents-1210b/b104-make-tsv.py   small readability fix
```

**Structure Decision**: one new lane folder under the research audit area, beside the RP-225, RP-227 and RP-237
outputs it builds on.

## Complexity Tracking

None.
