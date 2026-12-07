# Implementation Plan: RP-146 Red team C09

**Branch**: none (shared `main`, no branch; research feature) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-146-c09-redteam/spec.md`

## Summary

Systematic opposing literature review against claim C09 ("Versioned workspace persistence can improve computational
recoverability and provenance"). Phase 1 (blind) runs the 36 preregistered queries (9 per reason) on OpenAlex (pages 1-2,
per-page 10) plus Crossref repeats for a subset (as run after the key's HTTP 429: anonymous OpenAlex page 1 plus Crossref
top 15 for every query, a disclosed deviation that the owner rule forbids repeating; see spec Clarifications), logs every call, screens at least the top 15 hits each, verifies included
open-access works (PDF cached in docs/pdf, sha256, locator read) and drafts the opposing case per reason. Phase 2
(unblind) audits lit/C09.json, its review files, argument node and counterarguments against the red-team corpus and
gives verdicts and proposed wording.

## Technical Context

**Language/Version**: Python 3 stdlib only (run with `-I`), bash/curl for downloads; no C++/CMake changes
**Primary Dependencies**: OpenAlex works API (bearer key header only, per-page <= 10), Crossref REST API (User-Agent `MidiGenesis-research/0.1`), arxiv.org/pdf and publisher OA PDFs (USENIX, ACM OA) for full text
**Storage**: JSON / JSONL / CSV under docs/lab/paper/evidence/literature; PDFs in gitignored docs/pdf
**Testing**: JSON parse, JSONL line parse, CSV column check, quote-length (<15 words) check, sha256 recomputation
**Target Platform**: Windows 11, Git Bash
**Project Type**: research / literature review (documentation-only)
**Performance Goals**: n/a (polite sequential API use)
**Constraints**: blind phase ordering; write-set limited to spec dir + 3 lit files + new PDFs; no git writes; no LLM or paid APIs; no Semantic Scholar; key never logged
**Scale/Scope**: 4 reasons, 36 OpenAlex queries x 2 pages + ~12 Crossref calls, ~500 screened rows, ~12-20 verified works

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
specs/rp-146-c09-redteam/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/redteam-output.md
└── checklists/requirements.md, checklists/review.md
```

### Outputs

```text
docs/lab/paper/evidence/literature/redteam-C09.json
docs/lab/paper/evidence/literature/search-log-redteam-C09.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C09.csv
docs/pdf/<key>.pdf   (gitignored cache)
```

Scratch scripts live in the session scratchpad `redteam-c09/` (not in the repo).

**Structure Decision**: documentation-only; no source tree.

## Complexity Tracking

None.
