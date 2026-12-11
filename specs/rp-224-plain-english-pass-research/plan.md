# Implementation Plan: Plain-English pass on research living docs (RP-224)

**Branch**: research/paper (no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Now (new files only, under `docs/lab/research-review-audit/rp-224/`): the plain-English checklist, a baseline
measurement of the 11 target docs, a reader-review form, a diff-review form, a glossary proposal for engineering's
MG-1169 and a wave order tied to RP-223 and RP-235. Later (blocked): the rewrite of each target doc, its reader review
and its diff review, one doc at a time after that doc's last RP-223 wave and RP-235.

## Technical Context

**Language/Version**: none committed (Markdown and one tab-separated table). The baseline counts come from a throwaway
read-only script run with `python -I` from the session scratch folder, never committed; the method is written in words
in the baseline file.
**Primary Dependencies**: RP-189 merge map section 3 (target list, walk commit 23c675bff); the 11 target docs at the
research/paper head; RP-223 wave plan (when it exists); MG-1169 (engineering glossary, no spec yet)
**Storage**: `docs/lab/research-review-audit/rp-224/` (new folder)
**Testing**: quickstart.md checks (row counts, checklist size, forms present, 0 existing files changed)
**Target Platform**: repository documents only
**Project Type**: research documentation (doc-only)
**Performance Goals**: none
**Constraints**: no edit to any existing file now; no build, binary, token, ctest or money; no commit (the research
lead commits); plain English; no regex written
**Scale/Scope**: 11 target docs, about 228,000 words

## Constitution Check

| Principle | Check |
|---|---|
| I, II | No build or binary. Pass |
| III | No provider call; 0 USD. Pass |
| Python rule (CLAUDE.md) | No Python added to the repository. Pass |
| Docs system parked (owner 18:10) | No Sphinx, MyST or manual work; plain Markdown only. Pass |
| Workflow | Research edits only research docs, and only after blockers clear. Pass |

Re-check after design: pass.

## Project Structure

```text
specs/rp-224-plain-english-pass-research/   spec, plan, research, data-model, quickstart, tasks, status, checklists/
docs/lab/research-review-audit/rp-224/
  README.md              purpose, owner words, how to use the files, wave order and blockers
  checklist.md           the plain-English checklist (numbered yes/no checks)
  baseline.tsv           one row per target doc with counts at a named commit
  review-form.md         non-writer reader review form and diff-review form
  glossary-proposal.md   research terms with plain definitions, input to MG-1169
```

**Structure Decision**: one folder so a writer finds the stick, the forms and the order in one place.

## Complexity Tracking

None.
