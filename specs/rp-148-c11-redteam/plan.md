# Implementation Plan: RP-148 Red team C11

**Branch**: `main` (no branch; research feature) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-148-c11-redteam/spec.md`

## Summary

Systematic opposing literature review against claim C11 ("A provider-neutral layer enables scoped local-versus-remote
comparison"). Phase 1 (blind) runs the 44 preregistered queries (9 per reason plus 8 claim-level)
on OpenAlex (two pages of 10 each, so 20 hits screened per query) plus 9 Crossref repeats (rows 15), logs every call,
screens every hit, verifies included open-access works (PDF cached in docs/pdf, sha256, locator read) and drafts the
opposing case per reason. Phase 2 (unblind) audits lit/C11.json, its review files, argument node and counterarguments
against the red-team corpus and gives verdicts and proposed wording.

## Technical Context

**Language/Version**: Python 3 stdlib only (run with `-I`), curl for PDF downloads; no C++/CMake changes
**Primary Dependencies**: OpenAlex works API (bearer key header only, per-page 10), Crossref REST API (User-Agent `MidiGenesis-research/0.1`), DataCite for arXiv DOIs, arxiv.org/pdf for full text
**Storage**: JSON / JSONL / CSV under docs/lab/paper/evidence/literature; PDFs in gitignored docs/pdf
**Testing**: JSON parse, JSONL line parse, CSV column check, quote-length (<15 words) check, sha256 recomputation
**Target Platform**: Windows 11, Git Bash
**Project Type**: research / literature review (documentation-only)
**Performance Goals**: n/a (polite sequential API use)
**Constraints**: blind-phase ordering; write-set limited to spec dir + 3 lit files + new PDFs; no git writes; no LLM or paid APIs; no Semantic Scholar; no paywall or bot-check bypass (checklist review 2026-12-03; SSRN and ScienceDirect challenges were not bypassed); key never logged; do not touch .specify/feature.json
**Scale/Scope**: 4 reasons + claim level, ~97 search calls, ~700-900 screened rows, ~10-16 verified works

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
specs/rp-148-c11-redteam/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/redteam-output.md
└── checklists/requirements.md, checklists/review.md
```

### Outputs

```text
docs/lab/paper/evidence/literature/redteam-C11.json
docs/lab/paper/evidence/literature/search-log-redteam-C11.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C11.csv
docs/pdf/<arxiv-id or key>.pdf   (gitignored cache)
```

Scratch scripts live in the session scratchpad `redteam-c11/` (not in the repo).

**Structure Decision**: documentation-only; no source tree.

## Complexity Tracking

None.
