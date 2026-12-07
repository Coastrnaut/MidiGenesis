# Implementation Plan: Evidence C07-R1 (commit-time validation detects stale proposals)

**Branch**: `research/paper` (Spec Kit dir `rp-062-c07-r1-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-062-c07-r1-evidence/spec.md`

## Summary
Verify and merge the scout-contra candidate Bailis et al. 2014 (Coordination Avoidance, PVLDB 8(3), arXiv 1402.2237)
into C07-R1 `contrary` (revision 3, `merged_from: "scout-contra"`), keep the 4 counted links (1 direct: SeraEdit) and
MOODS as partial, and rewrite the argument note so it concedes over-refusal with Bailis et al. as its principled
source. Research data only; no product code.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`) for checks; JSON/JSONL/CSV research files
**Primary Dependencies**: OpenAlex (bearer key file, header only, never printed, logged or put in a URL; on HTTP 429 no keyless call, Crossref/DataCite/arXiv/Europe PMC instead), Crossref (`User-Agent: MidiGenesis-research/0.1`), arXiv PDF host (>= 3 s between fetches, 60 s on 429)
**Storage**: `docs/lab/paper/evidence/literature/C07.json`, `lit/search-log-C07.jsonl`, `lit/screening-C07.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C07-R1 has >= 3 counted full-text links, >= 1 direct; merged item has revision 3, merged_from, cache_sha256 equal to the recomputed hash; argument_note <= 4 sentences
**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the shared checkout `C:/GIT/MidiGenesis` was used before the owner moved research there on 2026-12-03; no git writes)
**Project Type**: research documentation (doc/research-only: no native build, no ctest)
**Performance Goals**: n/a (<= 60 OpenAlex searches per worker across RP-062..RP-065)
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 5 links (4 counted), 1 candidate

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries allowed by the worker brief; key never printed |
| V Evidence-backed delivery | PASS (adapted): candidate merged only after identity, hash and locator checks; stays unreviewed until re-review |
| VI Honest claims | PASS: MOODS kept partial; constructed stale cases stated; over-refusal conceded |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-062-c07-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/evidence/literature/C07.json              reason C07-R1 only (contrary, argument_note, note if needed)
docs/lab/paper/evidence/literature/search-log-C07.jsonl  verification queries appended
docs/lab/paper/evidence/literature/screening-C07.csv     one row per screened candidate
docs/pdf/arxiv-1402.2237.pdf             cached PDF (gitignored, already present)
```
**Structure Decision**: edit only C07-R1 inside the shared per-claim file; R2-R4 belong to RP-063..RP-065 and are
edited sequentially by the same worker, never concurrently.

## Complexity Tracking
None.
