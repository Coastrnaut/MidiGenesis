# Implementation Plan: RP-154 Red team C17

**Branch**: `research/paper` (research worktree; no git writes by the worker) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-154-c17-redteam/spec.md`

## Summary

Systematic opposing literature review against claim C17 ("Section-level plans can improve measurable full-song brief
adherence"). Phase 1 (blind) runs the 36 preregistered queries (9 per reason) on Crossref (top 20) and DataCite-arXiv
(top 15) because OpenAlex answered HTTP 429 `daily_budget`; logs every call with its source, screens hits, verifies
included open-access works (PDF cached in docs/pdf, sha256, locator read) and drafts the opposing case per reason.
Phase 2 (unblind) audits lit/C17.json, its reviews, argument node and counterarguments against the red-team corpus and
gives verdicts and proposed wording.

## Technical Context

**Language/Version**: Python 3 stdlib only (run with `-I`), curl for downloads; no C++/CMake changes
**Primary Dependencies**: Crossref and DataCite REST (User-Agent `MidiGenesis-research/0.1`); OpenAlex (bearer key
header only) when its budget allows; arxiv.org/pdf and OA publisher PDFs (ISMIR/TISMIR/ACL/NeurIPS open archives)
**Storage**: JSON / JSONL / CSV under docs/lab/paper/evidence/literature; PDFs in gitignored docs/pdf
**Testing**: JSON parse, JSONL line parse, CSV column check, quote-length (<15 words) check, sha256 recomputation
**Target Platform**: Windows 11, Git Bash
**Project Type**: research / literature review (documentation-only)
**Performance Goals**: n/a (polite sequential API use, <=1 request/s)
**Constraints**: blind phase ordering; write-set limited to spec dir + 3 lit files + new PDFs; no git writes; no LLM or
paid APIs; no Semantic Scholar; no arXiv API; key never logged; never add OpenAlex funds
**Scale/Scope**: 4 reasons, 36 queries x 2 sources = 72 logged calls, ~1200 screened rows estimated (delivered 719:
DataCite returned 0-7 hits for most queries; plus 16 supplementary calls), ~8-16 verified works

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
specs/rp-154-c17-redteam/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/redteam-output.md
└── checklists/requirements.md, checklists/review.md
```

### Outputs

```text
docs/lab/paper/evidence/literature/redteam-C17.json
docs/lab/paper/evidence/literature/search-log-redteam-C17.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C17.csv
docs/pdf/<arxiv-id or key>.pdf   (gitignored cache)
```

Scratch scripts live in the session scratchpad `redteam-c17/` (not in the repo).

**Structure Decision**: documentation-only; no source tree.

## Complexity Tracking

None.
