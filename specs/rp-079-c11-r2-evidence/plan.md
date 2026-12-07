# Implementation Plan: Evidence C11-R2 (RP-079)

**Branch**: `research/paper` (Spec Kit dir `rp-079-c11-r2-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-079-c11-r2-evidence/spec.md`

## Summary

Verify the four scout candidates touching C11-R2 (Verma, ReasonIF, CoIn from scout-llm; ToolBeHonest from
scout-contra) against registry identity, the cached open-access PDF in `docs/pdf/` and the locator. Merge Verma and,
if its locator shows per-model differences, ReasonIF into C11-R2 `links`; ToolBeHonest into C11-R2 `contrary`; CoIn
into C11-R3 `contrary` (reassignment recorded for RP-080). Drop and log failures. Revise the C11-R2 `argument_note`
(at most 4 sentences): structured-output support and served behaviour differ per provider and pinned version
(JSONSchemaBench, Chen, Gao, + Verma); budget-control differences stay "documented, not measured"; concede that
capability checks prevent unsupported requests, not weak answers (ToolBeHonest), and that validation retries can
absorb format variability (Verma). Research only; no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON edits and sha256; Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST (plain User-Agent), OpenAlex (bearer header from `openalex_key`, never
printed), ACL Anthology pages for the two ACL works, cached PDFs in `docs/pdf/` (all four present; hash prefixes
a14799a5, 176ef94d, 52d96500, 6fff4d5e match the records)
**Storage**: `docs/lab/paper/evidence/literature/C11.json` (C11-R2 links/contrary/note; C11-R3 contrary for CoIn),
`lit/search-log-C11.jsonl`, `lit/screening-C11.csv`
**Testing**: JSON parses; merged items carry candidate fields plus added fields; hashes match; note <= 4 sentences;
no budget statement cites a non-measuring work; governance/docs ctest unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (4 candidates; <= 12 registry calls)
**Constraints**: open access only; quotes < 15 words; no git writes; `.specify/feature.json` untouched; writes after
"proceed"; re-read `lit/C11.json` before every write (sibling RP-078/080/081 edit the same file, serialised in this
agent); arXiv fetch only on hash mismatch (>= 3 s apart, 60 s on 429)
**Scale/Scope**: 1 reason (+1 contrary item placed under C11-R3), 4 candidates, 3 counted links unchanged

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; Crossref/OpenAlex only; key only as a header |
| Evidence-backed delivery | PASS: merge only after identity, hash and locator checks; failures logged |
| Honest claims | PASS: budget clause not upgraded without a measuring link; merged items unreviewed until re-review |
| License / provenance | PASS: PDFs gitignored with sha256; quotes < 15 words |
| No co-author attribution / no git writes | PASS |
| Native build gates | N/A: research/doc-only |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-079-c11-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C11.json              C11-R2.links (+Verma, +ReasonIF?), C11-R2.contrary (+ToolBeHonest),
                                         C11-R2.argument_note, C11-R3.contrary (+CoIn)
docs/lab/paper/evidence/literature/search-log-C11.jsonl  verification queries tagged RP-079
docs/lab/paper/evidence/literature/screening-C11.csv     4 candidate decisions
docs/pdf/arxiv-2610.33949.pdf, acl-2026.findings-acl.1456.pdf, arxiv-2505.13778.pdf, acl-2024.emnlp-main.637.pdf
```

**Structure Decision**: Same merge contract as RP-078, plus the cross-reason placement rule for CoIn.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| CoIn merged under C11-R3, not its scout target C11-R2 | Its finding bears on cost-record verifiability, not capability support | Merging under C11-R2 would fail the "because" test; dropping it would lose a verified contrary result |
