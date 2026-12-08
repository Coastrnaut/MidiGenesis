# Implementation Plan: Evidence C11-R4 (RP-081)

**Branch**: `research/paper` (Spec Kit dir `rp-081-c11-r4-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-081-c11-r4-evidence/spec.md`

## Summary

Reconcile C11-R4's directness labels in `lit/C11.json` with the review (StableToolBench and Tam et al. become
"indirect", worker value kept in `directness_worker`; Chen et al. stays "direct"), confirm the three cached PDFs in
`docs/pdf/` still hash to the recorded values, log that no scout candidate targets C11-R4, and check that the
argument note follows from the counted links, concedes nondeterminism (Atil et al.) and root-cause ambiguity (Cemri et
al.) and uses Tam et al. only for what its locator shows. Research only; no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON edits, sha256 and sentence count
**Primary Dependencies**: `lit/C11.json`, `claim-evidence-matrix.csv`, review files `lit/review-C04-C05-C06-C11.json`,
`lit/review-rereview-C04-C05-C06-C10-C11-C12-C13-C14.json`, `lit/review-round2-C10-C11-C12-C14.json`; cached PDFs
`docs/pdf/acl-2024.findings-acl.664.pdf` (b74e974d), `arxiv-2307.09009.pdf` (7b77f272), `arxiv-2408.02442.pdf`
(172930a8, the Tam et al. arXiv version) — prefixes match the records
**Storage**: `lit/C11.json` (C11-R4 directness fields, note if needed), `lit/search-log-C11.jsonl`,
`lit/screening-C11.csv`
**Testing**: labels equal matrix (1 direct, 2 indirect); hashes match; note <= 4 sentences, names only counted links or
listed contrary items; governance/docs ctest unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (no registry calls expected)
**Constraints**: no new searches; no git writes; feature.json untouched; writes after "proceed"; re-read
`lit/C11.json` before writing
**Scale/Scope**: 1 reason, 0 candidates, 3 counted links (2 relabelled)

## Constitution Check

| Principle | Status |
|---|---|
| Honest claims | PASS: relabelling lowers, never raises, claimed directness; Tam effect sizes not used |
| Evidence-backed delivery | PASS: label source (matrix reviewer column) recorded per change |
| Offline / privacy | PASS: no network needed |
| No co-author attribution / no git writes | PASS |
| Native build gates | N/A: research/doc-only |

Post-design re-check: PASS.

## Project Structure

```text
specs/rp-081-c11-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-check.md
├── checklists/requirements.md
└── tasks.md
docs/lab/paper/evidence/literature/C11.json, search-log-C11.jsonl, screening-C11.csv   (Phase B)
```

**Structure Decision**: Same reason-check contract as RP-080.

## Complexity Tracking

None.
