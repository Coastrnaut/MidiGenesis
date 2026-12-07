# Implementation Plan: Evidence C07-R3 (hierarchical locks protect units; granularity sets the tradeoff)

**Branch**: `research/paper` (Spec Kit dir `rp-064-c07-r3-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-064-c07-r3-evidence/spec.md`

## Summary
Make C07-R3 internally consistent: fix the stale `note` ("links are indirect") so it distinguishes the 3 indirect
database/groupware links from the 2 direct music links (MOODS, SeraEdit); verify the argument note against the
round-2 "minor revision" comment (cost = MOODS p. 232; 34/110 = whole pipeline) and keep or minimally edit it; keep all
5 counted links. An optional bounded search for persistent-lock music studies runs only if budget remains. Research
data only.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`); JSON/JSONL/CSV research files
**Primary Dependencies**: none required; OpenAlex/Crossref only for the optional search
**Storage**: `docs/lab/paper/evidence/literature/C07.json` (reason C07-R3), `lit/search-log-C07.jsonl`, `lit/screening-C07.csv`
**Testing**: Python -I validators: JSON parses; C07-R3 >= 3 counted, >= 1 direct (expected 5 and 2); `note` contains no claim that all links are indirect; argument_note <= 4 sentences
**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the shared checkout `C:/GIT/MidiGenesis` was used before the owner moved research there on 2026-12-03; no git writes)
**Project Type**: research documentation (doc/research-only: no native build, no ctest)
**Performance Goals**: n/a (optional search <= 6 queries)
**Constraints**: writes only in the three lit files; JSON work keys not renamed; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 5 links, 0 candidates

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no required outbound access |
| V Evidence-backed delivery | PASS (adapted): note and directness labels reconciled; no unverified link added |
| VI Honest claims | PASS: per-role/per-patch vs persistent-lock gap kept; cost attribution corrected |
| VII License/provenance | PASS: no new PDFs unless the optional search finds one |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-064-c07-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/evidence/literature/C07.json              reason C07-R3 only (note; argument_note if non-compliant)
docs/lab/paper/evidence/literature/search-log-C07.jsonl  file-check line; optional queries tagged C07-R3
docs/lab/paper/evidence/literature/screening-C07.csv     rows only if the optional search examines hits
```
**Structure Decision**: edit only C07-R3; other reasons are edited sequentially by the same worker.

## Complexity Tracking
None.
