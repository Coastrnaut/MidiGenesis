# Implementation Plan: RP-139 Red team C02 (opposing literature review)

**Branch**: `rp-139-c02-redteam` (no branch; shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-139-c02-redteam/spec.md`

## Summary

Build the strongest evidence-based case against claim C02 ("Hierarchical musical plans can improve explicit
long-form structural control") and audit the paper's evidence selection. Phase 1 is blind (claim and reason wording
plus scope.md only): negations, 37 preregistered queries (10/9/9/9 for R1-R4), OpenAlex search with logging,
top-15 screening, full-text verification of included works. Phase 2 unblinds: compare against lit/C02.json, its
reviews, argument node and counterarguments, then give verdicts and wording.

## Technical Context

**Language/Version**: Python 3 (stdlib only, run with `-I`) for search, logging, hashing, JSON assembly; bash/curl for downloads
**Primary Dependencies**: OpenAlex works API (Bearer key header), Crossref REST (DOI identity), DataCite REST (arXiv DOIs), arxiv.org/pdf, publisher OA PDFs; pypdf/pdftotext if available for text extraction
**Storage**: docs/lab/paper/evidence/literature/redteam-C02.json, search-log-redteam-C02.jsonl, screening-redteam-C02.csv; PDFs in docs/pdf/ (gitignored); scratch in the session scratchpad redteam-c02/
**Testing**: JSON parse + schema key check, CSV column check, sha256 recomputation, quote word count < 15, >=8 queries/reason, >=15 screened per query (or all hits)
**Target Platform**: Windows 11 shared checkout (Git Bash)
**Project Type**: research / documentation (no C++, CMake, product code)
**Performance Goals**: n/a (polite API rate: sequential calls)
**Constraints**: no git writes; write only the listed paths; no Semantic Scholar, no paywall bypass, no LLM/paid calls; key never printed or logged; quotes < 15 words
**Scale/Scope**: 4 reasons, 37 queries, ~555 screening rows, roughly 8-20 verified evidence items

## Constitution Check

- I (native toolchain): not affected, no build changes. PASS
- II (offline core): no product network code; research HTTP calls only from the agent shell. PASS
- V (evidence-backed): evidence = logs, screening CSV, sha256-pinned PDFs and locators; research-only features skip native builds per owner speed rules. PASS
- VI (no unsupported claims): no listening or quality claims; red team reports others' measured results only. PASS
- VII (provenance/privacy): every work has identity and source; the OpenAlex key stays out of files and logs. PASS
- Research lead rule: no src/, CMake, presets, tests or MG IDs touched. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-139-c02-redteam/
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
docs/lab/paper/evidence/literature/redteam-C02.json
docs/lab/paper/evidence/literature/search-log-redteam-C02.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C02.csv
docs/pdf/<new OA PDFs>
```

**Structure Decision**: research-only; helper scripts live in the scratchpad (not committed).

## Complexity Tracking

None.
