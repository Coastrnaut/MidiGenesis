# Implementation Plan: Evidence C01-R3 (RP-040)

**Branch**: `research/paper` (Spec Kit dir `rp-040-c01-r3-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-040-c01-r3-evidence/spec.md`

## Summary

C01-R3 has 3 counted, all-indirect, non-music links. Verify Music Atelier (Hu et al., IJCAI 2026; scout-music,
proposed direct) — Crossref identity, hash of the cached IJCAI PDF, Sec 4.3 "Stability of Realization under Fixed
Reasoning" and Table 4/Fig 3 read — and merge it into `links` with `revision: 3`, `merged_from: "scout-music"`, or
drop it. Run and log at least 6 own queries across OpenAlex and Crossref for music-domain run-to-run variation (stored
as `no_direct_search` only if no direct link survives). Correct Yuan et al.'s label to indirect per the round-2
review. Rewrite the `argument_note` (<= 4 sentences): hosted-API variation (Atil, Ouyang), mechanism (Yuan), music
realisation variation (Music Atelier, idea-level), concession (local FP32 near-determinism; no note-level music
measurement; compiler repeatability is X1, not literature).

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV
**Primary Dependencies**: Crossref (DOI 10.24963/ijcai.2026/614), OpenAlex (W7213429028; bearer header), cached
`docs/pdf/ijcai2026-music-atelier.pdf` (source `https://www.ijcai.org/proceedings/2026/0614.pdf`)
**Storage**: `lit/C01.json`, `lit/search-log-C01.jsonl`, `lit/screening-C01.csv`
**Testing**: JSON parses; merged item fields; sha256 match; >= 6 new trail queries over >= 2 sources in the log;
directness labels match review; note <= 4 sentences; governance/docs ctest unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation (evidence record)
**Performance Goals**: <= 15 OpenAlex calls for this task (worker cap 60 shared across C01)
**Constraints**: as RP-038; no arXiv API; open access only
**Scale/Scope**: 1 reason, 1 candidate, 6+ trail queries, 1 label correction

## Constitution Check

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: registry calls only; key as header only |
| Evidence-backed delivery | PASS: merge only after identity/hash/locator checks; search trail logged |
| Honest claims | PASS: idea-level vs note-level limits stated; X1 kept as system evidence, not literature |
| License / provenance | PASS: publisher open proceedings PDF, cached outside git with sha256 |
| Native build gates | N/A: research/doc-only |

Post-design re-check: PASS.

## Project Structure

```text
specs/rp-040-c01-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md  contracts/no-direct-search.md
├── checklists/requirements.md
└── tasks.md
```

Phase B touches `lit/C01.json` (C01-R3.links, Yuan directness, optional `no_direct_search`, argument_note),
`lit/search-log-C01.jsonl`, `lit/screening-C01.csv`; `docs/pdf/ijcai2026-music-atelier.pdf` read only.

**Structure Decision**: RP-038 merge contract plus a no-direct-search contract for the query trail.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Fourth link on a reason with target 3 | Adds the first direct (music) study | Replacing a counted link would drop reviewed evidence for the hosted-API scope |
