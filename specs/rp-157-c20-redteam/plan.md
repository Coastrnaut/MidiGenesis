# Implementation Plan: RP-157 Red team C20

**Branch**: `main` (no branch; research feature) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-157-c20-redteam/spec.md`

## Summary

Systematic opposing literature review against claim C20 ("An openly documented hybrid platform can serve as a
reproducible computational research instrument"). Phase 1 (blind) runs the 44 preregistered queries (9 per reason plus
8 claim-level) on Crossref (rows 20) and DataCite arXiv (page size 10), because the OpenAlex works-search budget is
exhausted today (429); logs every call, screens every returned hit, verifies included open-access works (PDF cached in
docs/pdf, sha256, locator read) and drafts the opposing case per reason. Phase 2 (unblind) audits the current state of
lit/C20.json (read only; a concurrent Phase B agent edits it), the review files, argument node C20 and the
counterarguments C20 section against the red-team corpus and gives verdicts and proposed wording.

## Technical Context

**Language/Version**: Python 3 stdlib only (run with `-I`), curl for PDF downloads; no C++/CMake changes
**Primary Dependencies**: Crossref REST API and DataCite REST API (User-Agent `MidiGenesis-research/0.1`), Europe PMC
REST (optional), OpenAlex singleton ID lookups only (bearer key header only) while allowed, arxiv.org/pdf for full text
**Storage**: JSON / JSONL / CSV under docs/lab/paper/evidence/literature; PDFs in gitignored docs/pdf
**Testing**: JSON parse, JSONL line parse, CSV column check, quote-length (<15 words) check, sha256 recomputation
**Target Platform**: Windows 11, Git Bash
**Project Type**: research / literature review (documentation-only)
**Performance Goals**: n/a (polite sequential API use)
**Constraints**: blind-phase ordering; write-set limited to spec dir + 3 lit files + new PDFs; no git writes; no LLM or
paid APIs; no Semantic Scholar; no keyless OpenAlex; key never logged; do not touch .specify/feature.json; never write
lit/C20.json
**Scale/Scope**: 4 reasons + claim level, ~90-110 search calls, ~900-1300 screened rows, ~10-16 verified works

## Constitution Check

- I Native toolchain: not affected (no build artifacts). PASS
- II Offline core: no product network code; research HTTP only to allowed scholarly APIs. PASS
- V Evidence-backed: every included work verified with sha256 and locator. PASS
- VI Honest claims: the red team exists to remove unsupported claims; base rates reported for both sides. PASS
- VII Provenance/privacy: quotes under 15 words, sources recorded, key never written. PASS
Post-design re-check: PASS (no change).

## Project Structure

### Documentation (this feature)

```text
specs/rp-157-c20-redteam/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/redteam-output.md
└── checklists/requirements.md, checklists/review.md
```

### Outputs

```text
docs/lab/paper/evidence/literature/redteam-C20.json
docs/lab/paper/evidence/literature/search-log-redteam-C20.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C20.csv
docs/pdf/<arxiv-id or key>.pdf   (gitignored cache)
```

Scratch scripts live in the session scratchpad `redteam-c20/` (not in the repo).

**Structure Decision**: documentation-only; no source tree.

## Complexity Tracking

None.
