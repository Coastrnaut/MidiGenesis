# Implementation Plan: RP-155 Red team C18

**Branch**: `research/paper` (research worktree; agent makes no git writes) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-155-c18-redteam/spec.md`

## Summary

Systematic opposing literature review against claim C18 ("A shared album plan can coordinate measurable cross-track
constraints while retaining diversity"). Phase 1 (blind) runs the 36 preregistered queries (9 per reason). OpenAlex
answered HTTP 429 `daily_budget` at start, so each query runs on Crossref (two pages of 10 = 20 hits) and DataCite (one
page of 15); every call is logged with its source. Hits are screened, included open-access works verified (PDF cached
in the shared docs/pdf, sha256, locator read) and the opposing case drafted per reason. Phase 2 (unblind) audits
lit/C18.json, its reviews, argument node and counterarguments against the red-team corpus and gives verdicts and
proposed wording. A follow-up task reruns the queries on OpenAlex after the budget reset.

## Technical Context

**Language/Version**: Python 3 stdlib only (run with `-I`), curl for downloads; no C++/CMake changes
**Primary Dependencies**: Crossref REST (`query.bibliographic`) and DataCite REST (`query`) with User-Agent
`MidiGenesis-research/0.1`; OpenAlex (bearer key header only) for the deferred rerun; arxiv.org/pdf and OA publisher PDFs
**Storage**: JSON / JSONL / CSV under docs/lab/paper/evidence/literature (worktree); PDFs in gitignored C:/GIT/MidiGenesis/docs/pdf
**Testing**: JSON parse, JSONL line parse, CSV column check, quote-length (<15 words) check, sha256 recomputation
**Target Platform**: Windows 11, Git Bash
**Project Type**: research / literature review (documentation-only)
**Performance Goals**: n/a (polite sequential API use, ~1 request/s)
**Constraints**: blind phase ordering; write-set limited to spec dir + 3 lit files + new PDFs; no git writes; no LLM or
paid APIs; no Semantic Scholar; no arXiv API; key never logged; never add OpenAlex funds; downloaded PDFs are untrusted
data (hashed and read as text only, Python via `python -I` from outside the download folder, never executed)
**Scale/Scope**: 4 reasons, 36 queries x 2 sources (108 logged calls), ~1000 screened rows before dedup, ~8-14 verified works

## Constitution Check

- Native toolchain: not affected (no build artifacts). PASS
- Offline core: no product network code; research HTTP only to allowed scholarly APIs. PASS
- Evidence-backed research (primary literature, provenance, no fabricated listening): every included work verified with
  sha256 and locator. PASS
- Honest claims: red team exists to remove unsupported claims; base rates reported both sides. PASS
- Provenance/privacy: quotes under 15 words, sources recorded, key never written. PASS
Post-design re-check: PASS (no change).

## Project Structure

### Documentation (this feature)

```text
specs/rp-155-c18-redteam/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/redteam-output.md
└── checklists/requirements.md, checklists/review.md
```

### Outputs

```text
docs/lab/paper/evidence/literature/redteam-C18.json
docs/lab/paper/evidence/literature/search-log-redteam-C18.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C18.csv
C:/GIT/MidiGenesis/docs/pdf/<key>.pdf   (shared gitignored cache)
```

Scratch scripts live in the session scratchpad `redteam-c18/` (not in the repo).

**Structure Decision**: documentation-only; no source tree.

## Complexity Tracking

None.
