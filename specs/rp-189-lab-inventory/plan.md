# Implementation Plan: docs/lab dispositions and the first main cleanup batch

**Branch**: `research/clean-b` (batch: `research/clean-research-b1`) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-189-lab-inventory/spec.md`

## Summary

Build one disposition table for every research-owned docs/lab file by reading the trees of origin/main and
research/paper (git only, read-only), write a short summary, and prepare one main batch branch that deletes the
eligible top-level files of `docs/lab/research-review-audit/` and re-points their readers. Doc-only: no build, no
CTest, no token, no binary, no provider call.

## Technical Context

**Language/Version**: git and a scratch reading script outside the repository (not committed; no repository tooling
is added).
**Primary Dependencies**: git (`ls-tree`, `cat-file`, `log`, `grep`).
**Storage**: two tracked outputs on research/clean-b: `docs/lab/idea-inventory/lab-dispositions.tsv` and
`lab-dispositions.md`.
**Testing**: the checks in [quickstart.md](quickstart.md) (row counts, protected and code-read rows, reference scan on
the batch branch).
**Target Platform**: Windows, Git Bash.
**Project Type**: research documentation.
**Performance Goals**: none.
**Constraints**: holdout paths filtered from every listing; no edits to ledger.json, CLAUDE.md, frozen files,
deviations.md; steer.md, Codex TSVs and docs/lab/owner never opened; nothing pushed.
**Scale/Scope**: about 2,940 research-owned paths; batch under about 200 files.

## Constitution Check

- I (native toolchains): no build step; pass.
- II (offline, deterministic core): no network, no product change; pass.
- V (evidence-backed delivery): every count is reproducible from the named commits; pass.
- VI (honest quality): reader counts are stated as a floor (bare file names not counted); pass.
- VII (provenance): deleted files stay on research/paper and in history; frozen and registration paths untouched;
  pass.
- Python rule (CLAUDE.md): no Python is added to the repository; the reading script stays in the session scratch
  folder. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/rp-189-lab-inventory/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/dispositions-tsv.md
└── checklists/requirements.md, inventory-review.md
```

### Outputs

```text
docs/lab/idea-inventory/lab-dispositions.tsv   # one row per research-owned path (research/clean-b)
docs/lab/idea-inventory/lab-dispositions.md    # summary, merge groups, retired-study index, owner questions
branch research/clean-research-b1              # batch 1 from origin/main, local only
```

**Structure Decision**: outputs sit beside the other idea-inventory files on research/paper; the batch is a separate
worktree `.claude/worktrees/clb1`.

## Complexity Tracking

No violations.
