# Implementation Plan: RP-152 Red team C15 (opposing literature review)

**Branch**: `rp-152-c15-redteam` (no branch; shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-152-c15-redteam/spec.md`

## Summary

Build the strongest evidence-based case against claim C15 ("Explicit harmonic context and motifs can improve defined
melody-structure measures") and audit the paper's evidence selection. Phase 1 is blind (claim and reason wording plus
scope.md only): negations, 37 preregistered queries (10/9/9/9 for R1-R4), OpenAlex search (Crossref/Europe PMC
fallback if OpenAlex refuses) with logging, top-15 screening, full-text verification of included works. Phase 2
unblinds: compare against lit/C15.json (HEAD and working copy, read-only), its reviews, argument node and
counterarguments, then give verdicts and wording.

## Technical Context

**Language/Version**: Python 3 stdlib (run with `-I`) for search, logging, hashing, JSON assembly; curl for downloads
**Primary Dependencies**: OpenAlex works API (Bearer key header, per-page 10, two pages), Crossref REST (identity and fallback search), DataCite REST (arXiv DOIs), Europe PMC REST (fallback for perception queries), arxiv.org/pdf, publisher OA PDFs; pypdf or pdftotext for text extraction
**Storage**: docs/lab/paper/evidence/literature/redteam-C15.json, search-log-redteam-C15.jsonl, screening-redteam-C15.csv; PDFs in docs/pdf/ (gitignored); scratch in the session scratchpad redteam-c15/
**Testing**: JSON parse + schema key check, CSV column check, sha256 recomputation, quote word count < 15, >=8 queries/reason, >=15 screened per query (or all hits), base_rate equals CSV counts
**Target Platform**: Windows 11 shared checkout (Git Bash)
**Project Type**: research / documentation (no C++, CMake, product code)
**Performance Goals**: n/a (sequential polite API calls)
**Constraints**: no git writes; write only the listed paths; never write lit/C15.json; no Semantic Scholar, no paywall bypass, no LLM/paid calls; key never printed or logged; never add OpenAlex funds; quotes < 15 words
**Scale/Scope**: 4 reasons, 37 queries, ~555 screening rows, roughly 10-20 verified evidence items

## Constitution Check

- I (native toolchain): not affected, no build changes. PASS
- II (offline core): no product network code; research HTTP calls only from the agent shell. PASS
- V (evidence-backed): logs, screening CSV, sha256-pinned PDFs and locators; research-only features skip native builds. PASS
- VI (no unsupported claims): no listening or quality claims; red team reports others' measured results only. PASS
- VII (provenance/privacy): every work has identity and source; the OpenAlex key stays out of files and logs. PASS
- Research lead rule: no src/, CMake, presets, tests or MG IDs touched. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-152-c15-redteam/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/redteam-output.md
├── checklists/
└── tasks.md
```

### Output files

```text
docs/lab/paper/evidence/literature/redteam-C15.json
docs/lab/paper/evidence/literature/search-log-redteam-C15.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C15.csv
docs/pdf/<new OA PDFs>
```

**Structure Decision**: research-only; helper scripts live in the scratchpad (not committed).

## Complexity Tracking

None.
