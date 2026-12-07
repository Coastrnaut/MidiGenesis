# Implementation Plan: RP-138 Red team C01

**Branch**: none (shared `main`, no branch) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-138-c01-redteam/spec.md`

## Summary

A blind, preregistered opposing literature review against claim C01 (structured planning plus deterministic
compilation improves constraint adherence over direct note generation), followed by an unblinded audit of C01's own
evidence selection. Deliverables are three files under `docs/lab/paper/evidence/literature/` (red-team JSON, search log JSONL,
screening CSV) plus cached open-access PDFs in `docs/pdf/`. No product code, no builds.

## Technical Context

**Language/Version**: Python 3 (stdlib only, run with `-I`) for search calls, logging, hashing and JSON validation; scripts live in the scratch directory, not the repo
**Primary Dependencies**: OpenAlex works API (bearer key header), Crossref REST API, DataCite REST API, arXiv PDF endpoint; `curl`
**Storage**: JSON/JSONL/CSV files under `docs/lab/paper/evidence/literature/`; PDFs under gitignored `docs/pdf/`
**Testing**: JSON parse check, CSV column check, count checks (>=8 queries per reason, >=15 screened per query), quote length < 15 words, sha256 recomputation of cached PDFs
**Target Platform**: Windows shared checkout (Git Bash)
**Project Type**: research/documentation (literature review)
**Performance Goals**: N/A (polite API pacing; <=4 helper processes)
**Constraints**: blind phase before reading C01 sources; write only the allowed paths; no git writes; key never logged; no Semantic Scholar, no paywall bypass, no LLM API calls; quotes under 15 words
**Scale/Scope**: 4 reasons, 34 preregistered queries, ~500 screened rows, ~8-16 verified evidence entries

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- Native toolchain / core Qt-free / MIDI correctness: not touched (no product code). PASS.
- Offline default and provider rules: the only network use is free scholarly metadata and open-access PDF retrieval by the research agent, not by the product; no provider/LLM spend. PASS.
- Research rule (primary literature, provenance, no fabricated listening): every included work is identity-resolved, cached with sha256, locator read. PASS.
- No artist imitation / license: no music content copied; quotes under 15 words. PASS.
- Research does not implement: no src/, CMake, tests, MG IDs. PASS.

Post-design re-check: PASS (design adds only data files and docs in allowed paths).

## Project Structure

### Documentation (this feature)

```text
specs/rp-138-c01-redteam/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/redteam-output.md
├── checklists/
└── tasks.md
```

### Outputs (repository root)

```text
docs/lab/paper/evidence/literature/redteam-C01.json
docs/lab/paper/evidence/literature/search-log-redteam-C01.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C01.csv
docs/pdf/<work_key>.pdf          (gitignored cache)
```

**Structure Decision**: research-only; helper scripts stay in the session scratch directory
(`.../scratchpad/redteam-c01/`) and are not committed.

## Complexity Tracking

No violations.
