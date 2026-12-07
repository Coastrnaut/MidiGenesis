# Implementation Plan: RP-153 Red team C16

**Branch**: `main` (no branch; research feature) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-153-c16-redteam/spec.md`

## Summary

Systematic opposing literature review against claim C16 ("Explicit rhythmic and expressive parameters can improve
control of measurable performance attributes"). Phase 1 (blind) runs the 36 preregistered queries (9 per reason) on
Crossref (two pages of 10 = 20 hits each) because OpenAlex answers 429 daily_budget, plus DataCite arXiv (10 hits) for
arXiv coverage; logs every call with its source, screens hits, verifies included open-access works (PDF cached in
docs/pdf, sha256, locator read) and drafts the opposing case per reason. Phase 2 (unblind) audits lit/C16.json, its
reviews, argument node and counterarguments against the red-team corpus and gives verdicts and proposed wording.

## Technical Context

**Language/Version**: Python 3 stdlib only (run with `-I`), curl for downloads; no C++/CMake changes
**Primary Dependencies**: Crossref/DataCite REST (User-Agent `MidiGenesis-research/0.1`), OpenAlex (bearer header only,
currently budget-exhausted), arxiv.org/pdf and OA publisher PDFs
**Storage**: JSON / JSONL / CSV under docs/lab/paper/evidence/literature; PDFs in gitignored docs/pdf
**Testing**: JSON parse, JSONL line parse, CSV column check, quote-length (<15 words) check, sha256 recomputation
**Target Platform**: Windows 11, Git Bash
**Project Type**: research / literature review (documentation-only)
**Performance Goals**: n/a (polite sequential API use)
**Constraints**: blind phase ordering; write-set limited to spec dir + 3 lit files + new PDFs; no git writes; no LLM or
paid APIs; no Semantic Scholar; no arXiv API; key never logged; never add OpenAlex funds (first round). Supplementary R2 round
(T016-T020, spec FR-010): writes only the three new `redteam-C16-R2` lit files; after an OpenAlex 429 it may use
Crossref, the arXiv API (>= 3 s between calls) or Europe PMC, source logged per call; never keyless OpenAlex
**Scale/Scope**: 4 reasons, 36 queries x (2 Crossref pages + 1 DataCite page), ~1000 screened rows, ~8-14 verified works

## Constitution Check

- I Native toolchain: not affected (no build artifacts). PASS
- II Offline core: no product network code; research HTTP only to allowed scholarly APIs. PASS
- V Evidence-backed: every included work verified with sha256 and locator. PASS
- VI Honest claims: red team exists to remove unsupported claims; base rates reported both sides. PASS
- VII Provenance/privacy: quotes under 15 words, sources recorded, key never written. PASS
Post-design re-check: PASS (no change).

## Project Structure

### Documentation (this feature)

```text
specs/rp-153-c16-redteam/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/redteam-output.md
└── checklists/requirements.md, checklists/review.md
```

### Outputs

```text
docs/lab/paper/evidence/literature/redteam-C16.json
docs/lab/paper/evidence/literature/search-log-redteam-C16.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C16.csv
docs/pdf/<arxiv-id or key>.pdf   (gitignored cache)
```

Scratch scripts live in the session scratchpad `redteam-c16/` (not in the repo).

**Structure Decision**: documentation-only; no source tree.

## Complexity Tracking

None.
