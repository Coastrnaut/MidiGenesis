# Implementation Plan: Evidence C03-R1 (rules encode known constraints)

**Branch**: `research/paper` (Spec Kit dir `rp-046-c03-r1-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-046-c03-r1-evidence/spec.md`

## Summary
Reconcile the directness of C03-R1's three counted links (surveys become indirect, MorpheuS stays direct), verify and
merge the scout-contra candidate Yeh et al. 2021 into C03-R1 `contrary` (revision 3, `merged_from: "scout-contra"`),
and rewrite the argument note so it concedes the listener-preference result. Research data only; no product code.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`) for checks; JSON/JSONL/CSV research files
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref (`User-Agent: MidiGenesis-research/0.1`), arXiv PDF host (>= 3 s between fetches)
**Storage**: `docs/lab/paper/evidence/literature/C03.json`, `lit/search-log-C03.jsonl`, `lit/screening-C03.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C03-R1 has >= 3 counted full-text links, >= 1 direct; merged item has revision 3, merged_from, cache_sha256 matching the recomputed hash; argument_note <= 4 sentences
**Target Platform**: Windows; originally the shared checkout `C:/GIT/MidiGenesis`, since 2026-12-03 the research worktree `.claude/worktrees/research-paper` (no git writes; the lead commits)
**Project Type**: research documentation (doc/research-only: no native build, no ctest)
**Performance Goals**: n/a (<= 60 OpenAlex searches; arXiv >= 3 s; 60 s wait on HTTP 429)
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 3 links, 1 candidate

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries allowed by the worker brief; key never printed |
| V Evidence-backed delivery | PASS (adapted): candidate merged only after identity, hash and locator checks; stays unreviewed until re-review |
| VI Honest claims | PASS: directness downgraded where the strict definition requires; contrary result conceded |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-046-c03-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/evidence/literature/C03.json              reason C03-R1 only (links directness, contrary, argument_note)
docs/lab/paper/evidence/literature/search-log-C03.jsonl  verification queries appended
docs/lab/paper/evidence/literature/screening-C03.csv     one row per screened candidate
docs/pdf/                                cached PDF (gitignored)
```
**Structure Decision**: edit only C03-R1 inside the shared per-claim file; other reasons belong to RP-047..RP-049 and
are edited sequentially by the same worker, never concurrently.

## Complexity Tracking
None.
