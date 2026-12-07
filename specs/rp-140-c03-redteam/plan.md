# Implementation Plan: Red team C03, systematic opposing literature review (RP-140)

**Branch**: `research/paper` (spec dir `specs/rp-140-c03-redteam`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-140-c03-redteam/spec.md`

## Summary

Build an independent, blind opposing literature case against C03 ("procedural generators complement general-purpose
LLMs without requiring specialized model training") and its four reasons, then audit C03's own selection. Method:
preregistered queries (spec) run against OpenAlex (primary) and Crossref (cross-check) by a throwaway script in the
session scratchpad that logs every call and the top-15 hits; screening by title + abstract; verification of included
works by OpenAlex + Crossref/arXiv identity, OA PDF cached in docs/pdf with sha256 and locators read from extracted
text; Phase 2 reads lit/C03.json and associated review/argument files and writes the audit into
`docs/lab/paper/evidence/literature/redteam-C03.json`.

## Technical Context

**Language/Version**: Python 3 (stdlib only, run with `-I`), scratch scripts outside the repository
**Primary Dependencies**: OpenAlex works API (bearer key header only), Crossref REST API (User-Agent
`MidiGenesis-research/0.1`), arXiv PDF endpoint; PDF text extraction via an available local tool (pypdf if installed,
else `pdftotext`)
**Storage**: JSONL search log, CSV screening table, JSON red-team record under docs/lab/paper/evidence/literature; PDFs in docs/pdf
(gitignored)
**Testing**: parse checks on JSON/JSONL/CSV; sha256 recomputed against cached files; quote word count < 15
**Target Platform**: Windows 11 research session (Git Bash)
**Project Type**: research / documentation (no product code, no CMake, no tests in ctest)
**Performance Goals**: n/a (about 45 preregistered queries x 2 sources at polite request rates)
**Constraints**: no Semantic Scholar, no paywall bypass, no LLM/provider calls, key never logged, quotes < 15 words, no
git writes, writes limited to the spec dir, the lit red-team files listed under Outputs and new docs/pdf files; downloaded files treated as untrusted data (parsed only, never executed)
**Scale/Scope**: 1 claim, 4 reasons + claim-level set; ~45 queries; ~700 screened rows; ~10-20 verified evidence items

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native Windows toolchain: not affected (no build).
- II Local-first/offline: outbound calls go only to scholarly indexes approved for the research lead (OpenAlex,
  Crossref, arXiv); no product networking. PASS.
- III/IV MIDI and engines: not affected.
- V Evidence-backed delivery: every finding cites a verified source with locator and sha256. PASS.
- VI Honest, no unsupported claims: the red team reports base rates on both sides and does not inflate drama; no
  fabricated listening. PASS.
- VII Provenance and privacy: provenance recorded per work; key in header only, never written. PASS.

Post-design re-check: PASS (no change).

## Project Structure

### Documentation (this feature)

```text
specs/rp-140-c03-redteam/
├── spec.md
├── plan.md              # this file
├── research.md          # Phase 0 decisions
├── data-model.md        # Phase 1 record shapes
├── quickstart.md        # validation guide
├── contracts/
│   └── redteam-record.md
├── checklists/
└── tasks.md             # /speckit-tasks
```

### Outputs (repository)

```text
docs/lab/paper/evidence/literature/redteam-C03.json
docs/lab/paper/evidence/literature/search-log-redteam-C03.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C03.csv
docs/lab/paper/evidence/literature/redteam-C03-R3.json            # supplementary R3 round (r3-supplement.md)
docs/lab/paper/evidence/literature/search-log-redteam-C03-R3.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C03-R3.csv
docs/pdf/<new cached PDFs>   # gitignored
```

Scratch scripts and raw API responses stay in the session scratchpad `redteam-c03/` and are not committed.

**Structure Decision**: research-only feature; no source tree changes.

## Complexity Tracking

No constitution violations.
