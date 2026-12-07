# Implementation Plan: Evidence C17-R3 (RP-104)

**Branch**: `research/paper` (Spec Kit dir `rp-104-c17-r3-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-104-c17-r3-evidence/spec.md`

## Summary
Verify the 7 scout entries for C17-R3 and merge them: Tan et al. 2022 (direct) and Dai et al. 2021 (direct) for
two-sided seam generation and checkable boundary conventions in generated output; Temperley 2011, Nobile 2022 and
Dahale et al. 2022 (indirect); Huang et al. 2020 (indirect, only if its two-sided bridging passes the why test); de
Clercq 2017 into `contrary`. Align Chang et al. to `indirect` (matrix). Rewrite the `argument_note` conceding the null
listener result and boundary ambiguity. No `no_direct_search` (1 counted direct link). Research only; umbrella pipeline
of `specs/rp-001-evidence-round2`.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for hashing and JSON edits; Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer header only), Crossref (MTO DOIs), DataCite (Zenodo DOIs of Dai et al. 2021:
5625667 and C01's 5574609), arXiv direct PDF only for re-fetch (>= 3 s, 60 s on 429); `pdftotext` or equivalent
**Storage**: `docs/lab/paper/evidence/literature/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv`; PDFs in `docs/pdf/`
(`arxiv-2210.02829.pdf`, `arxiv-2010.05388.pdf`, `mto-temperley2011-cadential-iv.pdf`, `arxiv-2109.00663.pdf`,
`mto-nobile2022-teleology.pdf`, `arxiv-2209.00291.pdf`, `mto-declercq2017-ambiguity.pdf` present)
**Testing**: JSON parses; [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper, Windows; owner rule 2026-12-03); PDF cache stays in the shared `C:/GIT/MidiGenesis/docs/pdf/`
**Project Type**: research documentation feature (no native build)
**Performance Goals**: n/a; OpenAlex calls for the whole C17 package <= 60
**Constraints**: open access only; quotes < 15 words; no git writes; no `.specify/feature.json`; writes only in the
three C17 lit files and this directory; Phase B after "proceed" and after RP-103's write (serial writer)
**Scale/Scope**: 1 reason, 7 candidates (6 support, 1 contrary), 1 directness alignment, 1 cross-claim key check

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: scholarly registries only; no personal data |
| V Evidence-backed delivery | PASS (adapted): each merge verified; drops logged; trace table kept |
| VI Honest claims | PASS: directness by own reading against the umbrella definition, scout overrides traced; null listener result and boundary ambiguity conceded; counted links only for closure |
| VII License/provenance | PASS: PDFs outside git with sha256; quotes < 15 words; no copied music |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-104-c17-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
├── trace.md            (Phase B)
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/C17.json              reason C17-R3: links, contrary, Chang directness, argument_note, note
docs/lab/paper/evidence/literature/search-log-C17.jsonl  identity lookups (notes tag RP-104)
docs/lab/paper/evidence/literature/screening-C17.csv     7 decisions
docs/pdf/                                cached PDFs
```
**Structure Decision**: edit only the C17-R3 object inside `C17.json`; runs after RP-103, before RP-105.

## Complexity Tracking
| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| 7 candidates, above the 3-link target | brief: merge all verified scout candidates; 3 is a target, not a cap | merging only 3 would discard verified limiting evidence (Temperley 41%, Nobile post-1991) |
