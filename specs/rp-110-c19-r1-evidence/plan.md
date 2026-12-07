# Implementation Plan: Evidence C19-R1 (provenance traces transformations)

**Branch**: `research/paper` (Spec Kit dir `rp-110-c19-r1-evidence`; ledger RP-110) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-110-c19-r1-evidence/spec.md`

## Summary

Verify the two scout-eval candidates for C19-R1 (Souza et al. 2021, workflow provenance across the scientific ML
lifecycle; Morreale et al. 2025, Attribution-by-design, a framework paper on inference-time provenance in generative
music) independently, merge those that pass identity, cache, locator and worker-brief eligibility checks (revision 3,
`merged_from: "scout-eval"`, `music_domain`), and rewrite the C19-R1 `argument_note` from counted and newly merged
works only. No link is measured on music, so C19-R1 gets a one-line `no_direct_search` backed by at least 6 new
RP-110 queries over OpenAlex and Crossref. Research only: no code, no builds, no git writes. Implementation waits for
the lead's "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`) one-off edits of JSON, JSONL and CSV; scripts kept
in the scratch directory `.../scratchpad/sk-c19/`.

**Primary Dependencies**: OpenAlex (bearer key read from `openalex_key` at call time, never printed); Crossref for DOIs;
arXiv records for preprints (found via OpenAlex); `pdftotext` for reading cached PDFs.

**Storage**: `docs/lab/paper/evidence/literature/C19.json` (reason C19-R1 object only), `lit/search-log-C19.jsonl`,
`lit/screening-C19.csv`. PDFs in `docs/pdf/` (gitignored); both candidates present with matching sha256 (research R1).
Per-candidate verification table: `specs/rp-110-c19-r1-evidence/verification.md` (audit trace kept in the feature
directory).

**Testing**: JSON parses; recomputed sha256 equals recorded; note has 4 sentences or fewer; one screening row per
candidate; at least 6 RP-110 search-log lines over at least 2 sources; reasons C19-R2..R4 and claim-level fields
unchanged by RP-110 (compare JSON dumps); `ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected (no
MG spec, ledger or src change).

**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper,
owner rule 2026-12-03); PDFs in the shared gitignored cache `C:/GIT/MidiGenesis/docs/pdf/`. On a keyed OpenAlex HTTP 429
the worker uses Crossref, DataCite, the arXiv API or Europe PMC (never keyless OpenAlex) and logs the 429.

**Project Type**: research evidence record.

**Performance Goals**: at most 30 OpenAlex/Crossref calls for RP-110; no arXiv fetch expected (both cached); any fetch
at least 3 s apart, 60 s wait on HTTP 429.

**Constraints**: lawful open access only; quotes under 15 words; no padding; writes limited to the three lit files and
this feature directory; `.specify/feature.json` persist step skipped (shared checkout); another agent edits
`lit/C19.json` until "proceed"; RP-111..RP-113 edit other reasons of the same file, so each feature re-reads the file
and edits only its reason.

**Scale/Scope**: 2 candidates; 1 reason; 1 argument note; 1 `no_direct_search` line.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build (doc/research-only rule) |
| II Offline core / VII privacy | PASS: outbound only to scholarly registries allowed by the brief; key only as a header; no personal data sent |
| V Evidence-backed delivery | PASS (adapted): identity, cached-file hash and locator read by this worker; merged entries not counted until re-review |
| VI Honest claims | PASS: no-direct state recorded, not hidden; framework paper not counted as measurement; contrary result conceded |
| VII License/provenance | PASS: PDFs stay outside git with sha256 and source URL; short quotes only; MIT preserved |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs; the spec dir is a research RP feature |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-110-c19-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c19-r1-merge.md
├── checklists/requirements.md, checklists/evidence.md
├── verification.md      (created at implement: per-candidate audit table)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C19.json              reason C19-R1: links[], argument_note(+revision), no_direct_search
docs/lab/paper/evidence/literature/search-log-C19.jsonl  appended query and lookup lines tagged RP-110
docs/lab/paper/evidence/literature/screening-C19.csv     appended screening rows (reason starts "RP-110:")
docs/pdf/                                cached PDFs (read only)
docs/lab/paper/evidence/literature/candidates/scout-eval/C19-R1.json   input (read only)
```

**Structure Decision**: reuse the worker-brief schema and the umbrella contract
(`specs/rp-001-evidence-round2/contracts/reason-evidence.md`), adding `revision`, `merged_from`, `music_domain` and a
`verification` block.

## Complexity Tracking

None.
