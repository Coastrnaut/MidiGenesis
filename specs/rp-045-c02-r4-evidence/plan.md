# Implementation Plan: Evidence C02-R4 (external validation of LLM-written plans)

**Branch**: `research/paper` (Spec Kit dir `rp-045-c02-r4-evidence`; ledger RP-045) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-045-c02-r4-evidence/spec.md`

## Summary

Verify three scout-llm candidates independently: Stechly et al. 2023 on self-critiquing plans, Gundawar et al. 2024 on LLM-Modulo travel planning, and Guan et al. 2023 on PDDL world models. Merge those that pass into C02-R4 `links` as indirect support, mainly for the 'external validator feedback improves plans' half, with revision 3 and `merged_from: scout-llm`. No candidate is a music study, so run at least 3 new targeted queries and write a `no_direct_search` trail of at least 6 queries over at least 2 sources, naming Dai et al. 2026 as the closest (partial) music work. Rewrite the `argument_note` to support both halves and concede three points: Self-Refine and self-correction on verifiable tasks, the shared research group, and the absence of music evidence. Research only: no code, no builds, no git writes. Implementation waits for the lead's "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`) one-off edits of JSON, JSONL and CSV, run from the
scratch directory.

**Primary Dependencies**:

- OpenAlex (bearer key read from file at call time, sent only as a header, never printed, logged or written).
- Crossref and DataCite for identity.
- Local PDF text extraction of cached files.

**Storage**: `docs/lab/paper/evidence/literature/C02.json` (reason C02-R4 only), `lit/search-log-C02.jsonl`, `lit/screening-C02.csv`.
PDFs are in `docs/pdf/` (gitignored).

**Testing**:

- JSON parses.
- The sha256 of each cached PDF equals the recorded value.
- Note length is 4 sentences or fewer.
- Counts (counted, merged, partial) are reported.
- `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is not affected, because nothing under `src/`,
  `specs/` for MG features or the ledger changes.

**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the
shared checkout was used before the owner moved research there on 2026-12-03); PDFs stay in the shared gitignored
`docs/pdf/` cache.

**Project Type**: research evidence record.

**Performance Goals**: 60 or fewer OpenAlex calls; arXiv PDF fetches at least 3 s apart, with a 60 s wait on HTTP 429.

**Constraints**:

- Lawful open access only.
- Quotes under 15 words.
- No padding.
- Write only the three lit files.
- No `.specify/feature.json` (the persist step was skipped).
- Another agent edits `lit/C02.json` concurrently until "proceed".

**Scale/Scope**: 3 candidates; at least 3 new queries; 1 reason; 1 argument note; 1 no_direct_search block.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build (doc/research-only rule) |
| II Offline core / VII privacy | PASS: outbound only to scholarly registries and arXiv allowed by the brief; key sent only as a header; no personal data |
| V Evidence-backed delivery | PASS (adapted): each merged link has identity, cached-file hash and locator read by this worker; merged links are not counted until re-review |
| VI Honest claims | PASS: contrary results kept and conceded; partial links not used as support; no padding |
| VII License/provenance | PASS: PDFs stay outside git, with sha256 and source URL; short quotes only; MIT preserved |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs; specs dir is a research RP feature |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-045-c02-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c02-r4-merge.md
├── checklists/requirements.md, checklists/evidence.md
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C02.json              reason C02-R4: links[], argument_note, (no_direct_search)
docs/lab/paper/evidence/literature/search-log-C02.jsonl  appended lookup/query lines
docs/lab/paper/evidence/literature/screening-C02.csv     appended screening rows
docs/pdf/                                cached PDFs (read only unless a copy is missing)
docs/lab/paper/docs/lab/paper/evidence/literature/candidates/scout-llm/C02-R4.json   input (read only)
```

**Structure Decision**: reuse the worker-brief schema and the umbrella contract
(`specs/rp-001-evidence-round2/contracts/reason-evidence.md`), adding only `revision`, `merged_from` and `no_direct_search`.

## Complexity Tracking

None.
