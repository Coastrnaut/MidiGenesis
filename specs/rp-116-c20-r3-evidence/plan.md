# Implementation Plan: Evidence C20-R3 (negative findings delimit hypotheses)

**Branch**: `research/paper` (Spec Kit dir `rp-116-c20-r3-evidence`; ledger RP-116) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-116-c20-r3-evidence/spec.md`

## Summary

C20-R3 has 3 counted direct links, none from music. Verify the one scout-repro candidate (Sturm 2013, GTZAN faults and
their effects on evaluation, arXiv 1306.1461), check once for a published version, and merge it as a direct music
link if identity, cache and locator pass. Back or remove the note's "no contrary study was found" by running at least
6 RP-116 contrary queries over OpenAlex and Crossref; merge any verified contrary work. Rewrite the note (revision 2)
from counted and newly merged works, conceding publication bias and benchmark-bound scope. Research only;
implementation waits for "proceed".

## Technical Context

**Language/Version**: none to build; Python 3 stdlib (`python -I`); scratch in `.../scratchpad/sk-c20/`.

**Primary Dependencies**: OpenAlex (bearer key, per-page at most 10), Crossref; arXiv PDF only by direct fetch if the
cache fails (at least 3 s apart); `pdftotext`.

**Storage**: `lit/C20.json` (C20-R3 object only), `lit/search-log-C20.jsonl`, `lit/screening-C20.csv`; PDF
`docs/pdf/repro-sturm-gtzan-1306.1461.pdf`; audit table `verification.md` (at implement).

**Testing**: JSON parses; sha256 match; note at most 4 sentences; at least 6 RP-116 contrary queries over 2 sources if
"no contrary" is kept; other reasons unchanged; governance/docs ctest subset unaffected.

**Target Platform**: the research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper; refreshed 2026-12-03).

**Project Type**: research evidence record.

**Performance Goals**: at most 20 registry calls.

**Constraints**: open access only; quotes under 15 words; writes limited to three lit files and this directory;
`.specify/feature.json` persist skipped; edits serialized with RP-114/115/117 (re-read
`lit/C20.json` before each write and change only the C20-R3 object).

**Scale/Scope**: 1 candidate; 6+ contrary queries; 1 reason; 1 note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: research-only |
| II Offline core / VII privacy | PASS: scholarly registries only; key as header |
| V Evidence-backed delivery | PASS (adapted): verified by this worker; merged not counted until re-review |
| VI Honest claims | PASS: "no contrary" backed by a logged search or removed; preprint status stated |
| VII License/provenance | PASS: PDFs outside git with sha256; short quotes |
| Research lead boundary | PASS |

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-116-c20-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c20-r3-merge.md
├── checklists/requirements.md, checklists/evidence.md
├── verification.md      (created at implement)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C20.json              reason C20-R3: links[], contrary[], argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C20.jsonl  lines tagged RP-116 (identity lookups and contrary queries)
docs/lab/paper/evidence/literature/screening-C20.csv     rows with reason "RP-116: ..."
docs/lab/paper/evidence/literature/candidates/scout-repro/C20-R3.json   input (read only)
```

**Structure Decision**: umbrella contract plus `revision`, `merged_from`, `music_domain`, `verification`.

## Complexity Tracking

None.
