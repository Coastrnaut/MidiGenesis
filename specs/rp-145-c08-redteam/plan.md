# Implementation Plan: RP-145 Red team C08

**Branch**: none (shared `main`, no branch) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-145-c08-redteam/spec.md`

## Summary

A blind, preregistered opposing literature review against claim C08 (editable symbolic outputs in MIDI/MusicXML
support deterministic roundtrip and cross-tool inspection), followed by an unblinded audit of C08's own evidence
selection. Deliverables: three files under `docs/lab/paper/evidence/literature/` (red-team JSON, search log JSONL, screening CSV)
plus cached open-access PDFs in `docs/pdf/`. No product code, no builds.

## Technical Context

**Language/Version**: Python 3 stdlib, run with `-I`; helper scripts in the scratch dir `.../scratchpad/redteam-c08/`
**Primary Dependencies**: OpenAlex works API (bearer key header, per-page 10, pages 1-2), Crossref REST (User-Agent `MidiGenesis-research/0.1`), DataCite if needed, arXiv PDF endpoint; `curl`
**Storage**: JSON/JSONL/CSV under `docs/lab/paper/evidence/literature/`; PDFs under gitignored `docs/pdf/`
**Testing**: JSON parse; CSV columns; counts (>=8 queries per reason, >=15 screened per call); quote < 15 words; sha256 recomputation
**Target Platform**: Windows shared checkout (Git Bash)
**Project Type**: research/documentation (literature review)
**Performance Goals**: polite pacing (<=4 helper processes)
**Constraints**: blind phase first; allowed paths only; no git writes; key never logged or in URL; no Semantic Scholar, paywall bypass or LLM calls; quotes under 15 words; lit/C08.json read-only (HEAD and working copy)
**Scale/Scope**: 4 reasons, 36 preregistered queries, ~540+ screened hits, ~8-16 verified evidence entries

## Constitution Check

- Native toolchain / Qt-free core / MIDI correctness: untouched. PASS.
- Offline default and provider rules: only scholarly metadata and OA PDF retrieval by the research agent; no provider spend. PASS.
- Research rule (primary literature, provenance, no fabricated listening): identity-resolved, sha256-cached, locator read. PASS.
- Licensing / no copying: quotes under 15 words, no music content copied. PASS.
- Research does not implement: no src/, CMake, tests or MG IDs. PASS.

Post-design re-check: PASS.

## Project Structure

```text
specs/rp-145-c08-redteam/{spec.md, plan.md, research.md, data-model.md, quickstart.md, contracts/redteam-output.md, checklists/, tasks.md}
docs/lab/paper/evidence/literature/redteam-C08.json
docs/lab/paper/evidence/literature/search-log-redteam-C08.jsonl
docs/lab/paper/evidence/literature/screening-redteam-C08.csv
docs/pdf/<work_key>.pdf   (gitignored cache)
```

**Structure Decision**: research-only; helper scripts stay in the scratch directory and are not committed.

## Complexity Tracking

No violations.
