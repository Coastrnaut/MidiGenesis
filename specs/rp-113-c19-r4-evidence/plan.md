# Implementation Plan: Evidence C19-R4 (novelty differs from aesthetic merit)

**Branch**: `research/paper` (Spec Kit dir `rp-113-c19-r4-evidence`; ledger RP-113) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-113-c19-r4-evidence/spec.md`

## Summary

Verify the three scout-eval candidates for C19-R4 (O'Toole and Horvat 2023, novelty and chart success in popular music;
Zioga et al. 2024, liking of melody-final notes by model-computed probability; Albury et al. 2023, liking versus rated
predictability and context effects), merge those that pass (revision 3, `merged_from: "scout-eval"`,
`music_domain: true`, all direct by the C19 rule if verified), and rewrite the C19-R4 `argument_note` from counted and
newly merged works only. The note replaces "no counterevidence" with a concession that novelty relates to liking and
success non-monotonically (an inverted U), so novelty cannot rank merit, and states the proxy and novelty-meaning
limits. Counted direct links exist, so no `no_direct_search`. Research only: no code, no builds, no git writes.
Implementation waits for "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`); scripts in `.../scratchpad/sk-c19/`.

**Primary Dependencies**: OpenAlex (bearer key from file, never printed); Crossref; `pdftotext`.

**Storage**: `docs/lab/paper/evidence/literature/C19.json` (reason C19-R4 only), `lit/search-log-C19.jsonl`, `lit/screening-C19.csv`.
PDFs in `docs/pdf/`: all three present with matching sha256 prefixes (research R1). Verification table:
`specs/rp-113-c19-r4-evidence/verification.md`.

**Testing**: JSON parses; sha256 equal; statistics in findings match the text; note 4 sentences or fewer and free of a
"no counterevidence" claim; one screening row per candidate; other reasons and claim fields unchanged by RP-113;
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected.

**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper,
owner rule 2026-12-03); PDFs in the shared gitignored cache `C:/GIT/MidiGenesis/docs/pdf/`. On a keyed OpenAlex HTTP 429
the worker uses Crossref, DataCite, the arXiv API or Europe PMC (never keyless OpenAlex) and logs the 429.

**Project Type**: research evidence record.

**Performance Goals**: at most 20 registry calls; no PDF fetch expected.

**Constraints**: lawful open access only; quotes under 15 words; writes limited to the three lit files and this feature
directory; `.specify/feature.json` persist step skipped; wait for "proceed"; re-read `lit/C19.json` and edit only
C19-R4; the claim-level `gaps` text and the ledger baseline mismatch are reported to the lead, not edited.

**Scale/Scope**: 3 candidates; 1 reason; 1 argument note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build (doc/research-only rule) |
| II Offline core / VII privacy | PASS: outbound only to scholarly registries; key only as a header |
| V Evidence-backed delivery | PASS (adapted): identity, hash, locator and statistics read by this worker; merged entries not counted until re-review |
| VI Honest claims | PASS: liking and success treated as proxies; non-monotonic relation conceded, not denied; no listening claim for MidiGenesis |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-113-c19-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c19-r4-merge.md
├── checklists/requirements.md, checklists/evidence.md
├── verification.md      (created at implement)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C19.json              reason C19-R4: links[] (contrary[] only if a monotonic finding appears), argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C19.jsonl  appended lookup lines tagged RP-113
docs/lab/paper/evidence/literature/screening-C19.csv     appended screening rows (reason starts "RP-113:")
docs/pdf/                                cached PDFs (read only)
docs/lab/paper/evidence/literature/candidates/scout-eval/C19-R4.json   input (read only)
```

**Structure Decision**: reuse the worker-brief schema and the umbrella contract
(`specs/rp-001-evidence-round2/contracts/reason-evidence.md`), adding `revision`, `merged_from`, `music_domain` and a
`verification` block.

## Complexity Tracking

None.
