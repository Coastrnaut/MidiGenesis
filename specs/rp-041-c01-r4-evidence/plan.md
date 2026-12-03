# Implementation Plan: Evidence C01-R4 (RP-041)

**Branch**: `research/paper` (Spec Kit dir `rp-041-c01-r4-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-041-c01-r4-evidence/spec.md`

## Summary

Verify two scout-music candidates for C01-R4 — Composer's Assistant (Malandro, ISMIR 2023; Zenodo DOI, arXiv
2301.12525) and MusIAC (Guo et al., EvoMUSART 2022; arXiv 2202.05528) — via OpenAlex/doi.org/Crossref identity,
cached-PDF hashes and their locators; merge each passing one into `links` as direct with `revision: 3` and
`merged_from: "scout-music"`, else drop and log. Rewrite the `argument_note` (<= 4 sentences) around the direct
music studies (SketchNet, Composer's Assistant, MusIAC) with DeepBach as origin, conceding that preservation is by
construction and unmeasured and that infills fall short of originals (SketchNet ratings, Composer's Assistant expert
comment). Research only; no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV
**Primary Dependencies**: OpenAlex (W4318752072, W4225570023; bearer header), doi.org/DataCite for
10.5281/zenodo.10265291, Crossref for 10.1007/978-3-031-03789-4_22; cached `docs/pdf/arxiv-2301.12525.pdf`,
`docs/pdf/arxiv-2202.05528.pdf`
**Storage**: `lit/C01.json`, `lit/search-log-C01.jsonl`, `lit/screening-C01.csv`
**Testing**: JSON parses; merged item fields; hashes match; version read stated; note <= 4 sentences;
governance/docs ctest unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation (evidence record)
**Performance Goals**: <= 6 registry calls
**Constraints**: as RP-038; Springer LNCS version not fetched (paywalled) — arXiv version read and stated
**Scale/Scope**: 1 reason, 2 candidates, 4 counted links unchanged

## Constitution Check

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: registry calls only |
| Evidence-backed delivery | PASS: identity/hash/locator checked before merge |
| Honest claims | PASS: version read stated; preservation-by-construction conceded |
| License / provenance | PASS: arXiv PDFs cached outside git with sha256; no paywall bypass |
| Native build gates | N/A: research/doc-only |

Post-design re-check: PASS.

## Project Structure

```text
specs/rp-041-c01-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md
```

Phase B touches `lit/C01.json` (C01-R4.links, argument_note), `lit/search-log-C01.jsonl`, `lit/screening-C01.csv`.

**Structure Decision**: Same merge contract as RP-038.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Up to 6 links on a reason with target 3 | Both additions are direct multi-track MIDI studies (umbrella allows extra direct links) | Replacing indirect links would discard reviewed mechanism-origin evidence |
