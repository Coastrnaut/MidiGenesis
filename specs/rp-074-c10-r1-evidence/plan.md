# Implementation Plan: Evidence C10-R1 (local processing keeps data from a remote operator)

**Branch**: `research/paper` (Spec Kit dir `rp-074-c10-r1-evidence`; ledger RP-074) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-074-c10-r1-evidence/spec.md`

## Summary

Verify the five scout candidates for C10-R1 (two supporting: LLM-Redactor, PoPETs GPT-app data flows; three contrary:
POMACS deployment scan, Ollama in the Wild, "Local Is Not a Sufficient Privacy Boundary") independently, merge those
that pass (revision 3, `merged_from`, `music_domain`), and rewrite the C10-R1 `argument_note` from counted and newly
merged works only. The note concedes that local serving is not automatically non-disclosing (exposed self-hosted
endpoints) and keeps the quality-cost concession. No `no_direct_search` is needed (PAPILLON is a counted direct link).
Research only: no code, no builds, no git writes. Implementation waits for the lead's "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`) one-off edits of JSON, JSONL and CSV, scripts kept
in the scratch directory `.../scratchpad/sk-c10/`.

**Primary Dependencies**: OpenAlex (bearer key read from file at call time, never printed); Crossref for DOIs; arXiv
records for preprints; `pdftotext` for reading the cached PDFs.

**Storage**: `docs/lab/paper/evidence/literature/C10.json` (reason C10-R1 object only), `lit/search-log-C10.jsonl`,
`lit/screening-C10.csv`. PDFs in `docs/pdf/` (gitignored); all five present with matching sha256 (research R1).

**Testing**: JSON parses; recomputed sha256 equals recorded; note has 4 sentences or fewer; screening has one row per
candidate; other reasons byte-identical before and after (compare their JSON dumps);
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected (no MG spec, ledger or src change).

**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch
research/paper; the shared checkout was used before the owner's 2026-12-03 worktree rule).

**Project Type**: research evidence record.

**Performance Goals**: at most 60 OpenAlex calls for all C10 work; no arXiv fetches expected (all cached); any fetch
at least 3 s apart, 60 s wait on HTTP 429.

**Constraints**: lawful open access only; quotes under 15 words; no padding; writes limited to the three lit files;
`.specify/feature.json` persist step skipped (shared checkout); another agent edits `lit/C10.json` until "proceed";
RP-075..RP-077 edit other reasons of the same file, so each feature re-reads the file and edits only its reason.

**Scale/Scope**: 5 candidates; 1 reason; 1 argument note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build (doc/research-only rule) |
| II Offline core / VII privacy | PASS: outbound only to scholarly registries allowed by the brief; key only as a header; no personal data sent |
| V Evidence-backed delivery | PASS (adapted): identity, cached-file hash and locator read by this worker; merged entries not counted until re-review |
| VI Honest claims | PASS: contrary results merged and conceded; by-construction findings not cited as measurements |
| VII License/provenance | PASS: PDFs stay outside git with sha256 and source URL; short quotes only; MIT preserved |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs; the spec dir is a research RP feature |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-074-c10-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c10-r1-merge.md
├── checklists/requirements.md, checklists/evidence.md
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C10.json              reason C10-R1: links[], contrary[], argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C10.jsonl  appended lookup lines tagged RP-074
docs/lab/paper/evidence/literature/screening-C10.csv     appended screening rows
docs/pdf/                                cached PDFs (read only)
docs/lab/paper/evidence/literature/candidates/scout-sys/C10-R1.json, scout-contra/C10.json   inputs (read only)
```

**Structure Decision**: reuse the worker-brief schema and the umbrella contract
(`specs/rp-001-evidence-round2/contracts/reason-evidence.md`), adding `revision`, `merged_from`, `music_domain` and a
`verification` block.

## Complexity Tracking

None.
