# Implementation Plan: Evidence C11-R3 (RP-080)

**Branch**: `research/paper` (Spec Kit dir `rp-080-c11-r3-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-080-c11-r3-evidence/spec.md`

## Summary

Confirm and log that no scout candidate targets C11-R3; confirm that the three counted links' directness matches the
review labels (FrugalGPT direct, Kapoor et al. direct, Hybrid LLM indirect) and that their cached PDFs in `docs/pdf/`
still hash to the recorded values; check the argument note against the round-2 verdict (cost, not latency;
latency descriptive); if RP-079 merged CoIn into C11-R3 `contrary`, add one concession clause on unverifiable
provider-reported usage and raise `argument_note_revision`. Research only; no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON reads/edits, sha256 and sentence count
**Primary Dependencies**: `lit/C11.json`, `claim-evidence-matrix.csv`, `lit/review-round2-C10-C11-C12-C14.json`,
`lit/candidates/scout-*/` (folder listing), cached PDFs `docs/pdf/arxiv-2305.05176.pdf`, `arxiv-2407.01502.pdf`,
`arxiv-2404.14618.pdf` (prefixes 035ae8b9, 1681013e, c0ebc210 match the records); RP-079's CoIn verification record
**Storage**: `lit/C11.json` (C11-R3 note only, if changed), `lit/search-log-C11.jsonl`, `lit/screening-C11.csv`
**Testing**: JSON parses; labels equal matrix; note <= 4 sentences and makes no latency claim attributed to a counted
link; governance/docs ctest unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (no registry calls expected)
**Constraints**: no new searches unless a counted link fails; no git writes; feature.json untouched; writes after
"proceed" and after RP-079 (CoIn placement); re-read `lit/C11.json` before writing
**Scale/Scope**: 1 reason, 0 scout candidates (+CoIn by reassignment), 3 counted links unchanged

## Constitution Check

| Principle | Status |
|---|---|
| Honest claims | PASS: latency not claimed from cost studies; tokenizer and serving caveats kept |
| Evidence-backed delivery | PASS: hash and label checks logged |
| Offline / privacy | PASS: no network needed |
| No co-author attribution / no git writes | PASS |
| Native build gates | N/A: research/doc-only |

Post-design re-check: PASS.

## Project Structure

```text
specs/rp-080-c11-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-check.md
├── checklists/requirements.md
└── tasks.md
docs/lab/paper/evidence/literature/C11.json, search-log-C11.jsonl, screening-C11.csv   (Phase B)
```

**Structure Decision**: A reason-check contract (no-candidate reason: labels, hashes, note) shared with RP-081.

## Complexity Tracking

None.
