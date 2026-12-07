# Implementation Plan: RP-144 Red team C07

**Branch**: `main` (no branch; research feature) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-144-c07-redteam/spec.md`

## Summary

Systematic opposing literature review against claim C07 ("Revision-aware edit contracts can preserve accepted
composition state under conflicting proposals"). Phase 1 (blind) runs the 36 preregistered queries (9 per reason) on
OpenAlex (two pages of 10, 20 screened) plus 8 Crossref repeats (15 screened), logs every call, screens the hits,
verifies included open-access works (PDF cached in docs/pdf, sha256, locator read) and drafts the opposing case per
reason. Phase 2 (unblind) audits lit/C07.json, its reviews, argument node and counterarguments against the red-team
corpus and gives verdicts and proposed wording.

## Technical Context

**Language/Version**: Python 3 stdlib only (run with `-I`), curl for downloads; no C++/CMake changes
**Primary Dependencies**: OpenAlex works API (bearer key header only, per-page 10), Crossref REST API (User-Agent `MidiGenesis-research/0.1`), DataCite REST API (arXiv prefix 10.48550; used when OpenAlex returned HTTP 429, never a keyless OpenAlex call), arxiv.org/pdf and publisher OA links for full text
**Storage**: JSON / JSONL / CSV under docs/lab/paper/evidence/literature; PDFs in gitignored docs/pdf
**Testing**: JSON parse, JSONL line parse, CSV column check, quote-length (<15 words) check, sha256 recomputation
**Target Platform**: Windows 11, Git Bash
**Project Type**: research / literature review (documentation-only)
**Performance Goals**: n/a (polite sequential API use)
**Constraints**: blind phase ordering; write-set limited to spec dir + 3 lit files + new PDFs; no git writes; no LLM or paid APIs; no Semantic Scholar; key sent only as a bearer header, never printed, logged or put in a URL
**Scale/Scope**: 4 reasons, 44 search calls, ~800 screened rows, ~10-20 verified works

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
specs/rp-144-c07-redteam/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/redteam-output.md
└── checklists/requirements.md, checklists/review.md
```

### Outputs

```text
docs/lab/paper/evidence/literature/redteam-C07.json
docs/lab/paper/evidence/literature/search-log-redteam-C07.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C07.csv
docs/pdf/<arxiv-id or key>.pdf   (gitignored cache)
```

Scratch scripts live in the session scratchpad `redteam-c07/` (not in the repo).

**Structure Decision**: documentation-only; no source tree.

## Complexity Tracking

None.
