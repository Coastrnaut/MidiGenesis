# Implementation Plan: Evidence C20-R1 (pinned environments address a measured re-execution failure source)

**Branch**: `research/paper` (Spec Kit dir `rp-114-c20-r1-evidence`; ledger RP-114) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-114-c20-r1-evidence/spec.md`

## Summary

Verify the six candidates that target C20-R1 (four scout-repro: mirdata, Six et al., Guix reproducible builds,
Reproducible Builds; two scout-contra: Trisovic et al., already counted, and Chen et al.) against the narrowed R1 text.
Merge supporting rebuild studies into `links` (indirect, non-music), failures that environment pinning does not address
into `contrary` (mirdata if its locator shows data-copy or loader effects; Chen et al. for GPU/library
nondeterminism), skip Trisovic as already present, and exclude Six et al. as off-reason. Rewrite the C20-R1
`argument_note` (revision 2) from counted and newly merged works only, keeping the nondeterminism, data and
seed-variance concessions. No `no_direct_search` (3 direct counted links). Research only: no code, no builds, no git
writes. Implementation waits for the lead's "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`) one-off edits of JSON, JSONL and CSV; scripts in the
scratch directory `.../scratchpad/sk-c20/`.

**Primary Dependencies**: OpenAlex (bearer key read from `openalex_key` at call time, never printed; per-page at most
10); Crossref for DOIs; DataCite/Zenodo for the mirdata DOI; arXiv records found via OpenAlex; `pdftotext` for cached
PDFs.

**Storage**: `docs/lab/paper/evidence/literature/C20.json` (C20-R1 object only), `lit/search-log-C20.jsonl`, `lit/screening-C20.csv`.
PDFs in `docs/pdf/` (gitignored); all six candidate files are present (research D1). Per-candidate audit table:
`specs/rp-114-c20-r1-evidence/verification.md` (created at implement).

**Testing**: JSON parses; recomputed sha256 equals recorded; note has at most 4 sentences; one screening row per
candidate; C20-R2..R4 and claim-level fields unchanged by RP-114 (JSON dump compare); `ctest --preset
windows-msvc-release -R "^(governance|docs)\."` unaffected (no MG spec, ledger or src change).

**Target Platform**: the research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper; refreshed 2026-12-03).

**Project Type**: research evidence record.

**Performance Goals**: at most 20 OpenAlex/Crossref/DataCite calls; no arXiv fetch expected (all cached); any fetch at
least 3 s apart, 60 s wait on HTTP 429.

**Constraints**: lawful open access only; quotes under 15 words; no padding; writes limited to the three lit files and
this feature directory; `.specify/feature.json` persist skipped (research worktree; never edit `.specify/feature.json`); another agent edits `lit/C20.json`
until "proceed"; RP-115..RP-117 edit other reasons of the same file, so each feature re-reads the file and edits only
its reason, serially.

**Scale/Scope**: 6 candidates; 1 reason; 1 argument note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build (doc/research-only rule) |
| II Offline core / VII privacy | PASS: outbound only to scholarly registries allowed by the brief; key only as a header; no personal data sent |
| V Evidence-backed delivery | PASS (adapted): identity, cached-file hash and locator read by this worker; merged entries not counted until re-review |
| VI Honest claims | PASS: off-scope candidates excluded or placed as contrary, not as support; nondeterminism and data failures conceded |
| VII License/provenance | PASS: PDFs stay outside git with sha256 and source URL; short quotes only; MIT preserved |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-114-c20-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c20-r1-merge.md
├── checklists/requirements.md, checklists/evidence.md
├── verification.md      (created at implement)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C20.json              reason C20-R1: links[], contrary[], argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C20.jsonl  appended lookups tagged RP-114
docs/lab/paper/evidence/literature/screening-C20.csv     appended rows (reason starts "RP-114:")
docs/pdf/                                cached PDFs (read only)
docs/lab/paper/evidence/literature/candidates/scout-repro/C20-R1.json, scout-contra/C20.json   inputs (read only)
```

**Structure Decision**: reuse the worker-brief schema and the umbrella contract
(`specs/rp-001-evidence-round2/contracts/reason-evidence.md`), adding `revision`, `merged_from`, `music_domain` and a
`verification` block.

## Complexity Tracking

None.
