# Implementation Plan: Simple public docs layout (RP-186)

**Branch**: `research/doc-layout` (worktree `.claude/worktrees/research-doc-layout`, based on origin/main 14bfa905a)
| **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-186-doc-layout/spec.md`; approved plan `out/rp186/summary-v2.md`,
`classification-v2.csv`, `references-v2.md` (research-paper worktree, gitignored).

## Summary

Move 38 non-public markdown pages and 12 merge sources from `docs/` to `docs/lab/reference/<path under docs/>`
(`docs/process/speckit.md` to `docs/lab/process/`) with `git mv`; keep a full lab copy of every kept page that is
trimmed; write three new public pages (`docs/cli/README.md`, `docs/mcp/README.md`, `docs/architecture/README.md`) and
trim the kept pages to the target sizes of the plan; rewrite every relative markdown link affected, in the same commit
as the move; write `docs/lab/process/rp186-engineering-followup.md` for the non-markdown readers. Verification uses
throwaway helpers in gitignored `out/rp186/` and the existing built `mg_repo_check` (copied to `out/rp186/bin/`,
read-only use) to measure which checks still pass.

## Technical Context

**Language/Version**: Markdown. Helpers: Python 3 standard library (`python -I`) in `out/rp186/` (link rewriter, link
checker, check-string finder, reference finder); shell wrappers for the existing `mg_repo_check` subcommands.
**Primary Dependencies**: git (`git mv`, rename detection); existing Release binaries from a warm slot build, used
read-only to run checks (no build here).
**Storage**: files in the repository only.
**Testing**: (1) link checker: zero broken relative links in public and moved pages, zero newly broken links in
`docs/`, `README.md`, `CONTRIBUTING.md`, `scripts/**/README.md`, `examples/README.md` versus the base;
(2) `git diff --name-status -M base..HEAD`: every move a rename (R), no path outside the allowed set;
(3) check-string finder: every plan string present at its stated location; `Supported revisions:` line byte-equal;
(4) baseline vs after run of 29 doc-related `mg_repo_check` runs and the `claims_docs` Python checks, reported (failures
expected where a check reads a moved path; these go to engineering).
**Target Platform**: GitHub repository view (relative links rendered by GitHub).
**Project Type**: documentation layout change.
**Performance Goals**: n/a.
**Constraints**: FR-010 edit allow-list; no MG/RP ids, round names or process talk on public pages except where a
check string requires it (README status markers, see research D5); no personal paths; no tracked Python.
**Scale/Scope**: 128 markdown files classified; 62 docs pages before, at most 20 after; ~10,100 lines before, target
~2,300 public lines after.

## Constitution Check

- VI Honest, measurable quality, no unsupported claims: public pages only restate what the moved pages and the product
  already state; no new claims.
- VII Provenance, privacy and license preservation: every original is kept with history (rename) or as a full copy;
  `docs/licenses/**` untouched; MIT license untouched; no personal paths.
- Research never implements product changes (CLAUDE.md research section): met. No src/, CMake, tests, tools or
  specs of other features are edited; non-markdown references are handed to engineering in the follow-up file.
- Qt-free core, offline default: not affected (documentation only).

Gate result: PASS (no violations). Re-checked after design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-186-doc-layout/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/layout.md        # final public tree, move map, check-string locations
└── checklists/requirements.md, review.md
```

### Repository paths touched

```text
README.md, CONTRIBUTING.md                     # trimmed in place (full copies in docs/lab/reference/root/)
docs/README.md                                 # rewritten as index
docs/guides/{quickstart,build,professional,ai-composer,engines,privacy-security,troubleshooting}.md   # kept, trimmed/merged
docs/cli/README.md, docs/mcp/README.md, docs/architecture/README.md                                   # new
docs/mgl/{README,grammar}.md, docs/samples/README.md                                                  # kept, trimmed
docs/lab/reference/**                          # moved, merged and copied originals (mirror of docs/ paths)
docs/lab/process/speckit.md, docs/lab/process/rp186-engineering-followup.md
docs/lab/**/*.md                               # link targets only, where a target moved
scripts/README.md, examples/README.md           # link targets only, if any target moved
```

**Structure Decision**: mirror layout under `docs/lab/reference/` so links between moved pages keep their relative
form; root originals under `docs/lab/reference/root/`.

## Commit groups (each one commit, links fixed inside it, pushed)

1. Spec Kit steps (specify, clarify, plan, checklist, tasks, analyze): spec directory only.
2. Moves: the 38 `move` files (+ link rewrite everywhere they were linked).
3. Lab copies of kept pages that will be trimmed (copy + link rewrite inside the copies).
4. Merges and new public pages: merge sources renamed to the lab, absorbing public pages rewritten, new
   `docs/cli/README.md`, `docs/mcp/README.md`, `docs/architecture/README.md` (+ link rewrite).
5. Trims of the remaining kept pages, README/CONTRIBUTING/docs index.
6. Follow-up file for engineering; status.md; converge.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| README keeps a short Status with round markers | `claims_docs` readme-status requires `<!--status:round-->Round N`, `<!--status:records-->N` and the per-round breakdown in `## Status` | dropping it fails a passing check that engineering has not retargeted |
| Drafting public pages in parallel subagents | 14 pages from ~5,000 source lines | serial drafting exceeds a single context; files are disjoint and the lead verifies and commits |
