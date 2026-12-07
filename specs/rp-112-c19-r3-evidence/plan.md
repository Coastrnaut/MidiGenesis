# Implementation Plan: Evidence C19-R3 (licensing metadata documents reference origins)

**Branch**: `research/paper` (Spec Kit dir `rp-112-c19-r3-evidence`; ledger RP-112) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-112-c19-r3-evidence/spec.md`

## Summary

Verify the two scout-eval candidates for C19-R3 (Stober and Dornis 2026, TISMIR legal overview arguing that
documenting training-data sources is the first step for rights assessment; Bandy and Vincent 2021, retrospective
datasheet for BookCorpus) independently, merge those that pass identity, cache, locator and eligibility checks
(revision 3, `merged_from: "scout-eval"`, `music_domain`), relabel Stober and Dornis as indirect (argued, not measured
on music), and rewrite the C19-R3 `argument_note` from counted and newly merged works only, conceding that licence
metadata documents origins only when present and verified. A counted direct link exists (Agnew et al.), so no
`no_direct_search`. Research only: no code, no builds, no git writes. Implementation waits for "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`); scripts in `.../scratchpad/sk-c19/`.

**Primary Dependencies**: OpenAlex (bearer key from file, never printed); Crossref; arXiv records via OpenAlex;
NeurIPS Datasets and Benchmarks proceedings page for the Bandy and Vincent twin; `pdftotext`.

**Storage**: `docs/lab/paper/evidence/literature/C19.json` (reason C19-R3 only), `lit/search-log-C19.jsonl`, `lit/screening-C19.csv`.
PDFs in `docs/pdf/`: both present with matching sha256 prefixes (research R1). Verification table:
`specs/rp-112-c19-r3-evidence/verification.md`.

**Testing**: JSON parses; sha256 equal; note 4 sentences or fewer; one screening row per candidate; other reasons and
claim fields unchanged by RP-112; `ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected.

**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper,
owner rule 2026-12-03); PDFs in the shared gitignored cache `C:/GIT/MidiGenesis/docs/pdf/`. On a keyed OpenAlex HTTP 429
the worker uses Crossref, DataCite, the arXiv API or Europe PMC (never keyless OpenAlex) and logs the 429.

**Project Type**: research evidence record.

**Performance Goals**: at most 20 registry calls; no PDF fetch expected unless the published BookCorpus datasheet is
retrieved (one fetch, open access).

**Constraints**: lawful open access only; quotes under 15 words; writes limited to the three lit files and this feature
directory; `.specify/feature.json` persist step skipped; wait for "proceed"; re-read `lit/C19.json` and edit only
C19-R3; the ledger baseline mismatch (2/0 vs 3/1) is reported to the lead, not edited.

**Scale/Scope**: 2 candidates; 1 reason; 1 argument note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build (doc/research-only rule) |
| II Offline core / VII privacy | PASS: outbound only to scholarly registries; key only as a header |
| V Evidence-backed delivery | PASS (adapted): identity, hash and locator read by this worker; merged entries not counted until re-review |
| VI Honest claims | PASS: legal argument worded as argument; unreliability of metadata conceded |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-112-c19-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c19-r3-merge.md
├── checklists/requirements.md, checklists/evidence.md
├── verification.md      (created at implement)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C19.json              reason C19-R3: links[], argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C19.jsonl  appended lookup lines tagged RP-112
docs/lab/paper/evidence/literature/screening-C19.csv     appended screening rows (reason starts "RP-112:")
docs/pdf/                                cached PDFs (read only)
docs/lab/paper/evidence/literature/candidates/scout-eval/C19-R3.json   input (read only)
```

**Structure Decision**: reuse the worker-brief schema and the umbrella contract
(`specs/rp-001-evidence-round2/contracts/reason-evidence.md`), adding `revision`, `merged_from`, `music_domain` and a
`verification` block.

## Complexity Tracking

None.
