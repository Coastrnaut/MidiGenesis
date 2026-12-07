# Implementation Plan: Evidence C19-R2 (similarity flags possible overlap)

**Branch**: `research/paper` (Spec Kit dir `rp-111-c19-r2-evidence`; ledger RP-111) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-111-c19-r2-evidence/spec.md`

## Summary

Verify the three scout candidates bearing on C19-R2 (one supporting: Deng et al., perceived similarity versus causal
attribution in music generation, arXiv 2312.06646; two contrary: Flexer 2014, inter-rater agreement bound in MIREX
audio similarity; Daikoku et al. 2020, weak human-machine similarity agreement in a global sample), merge those that
pass (revision 3, `merged_from`, `music_domain: true`), relabel directness by the C19 rule (measured on music, modality
recorded), and rewrite the C19-R2 `argument_note` from counted and newly merged works only, conceding the bounded
validity of similarity judgements and the audio-to-symbolic gap. C19-R2 already has 3 counted direct links, so no
`no_direct_search`. Research only: no code, no builds, no git writes. Implementation waits for the lead's "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`) one-off edits of JSON, JSONL and CSV; scripts in
`.../scratchpad/sk-c19/`.

**Primary Dependencies**: OpenAlex (bearer key read from file at call time, never printed); Crossref for DOIs; DataCite
for the Zenodo and PsyArXiv DOIs; arXiv records via OpenAlex; `pdftotext`.

**Storage**: `docs/lab/paper/evidence/literature/C19.json` (reason C19-R2 object only), `lit/search-log-C19.jsonl`,
`lit/screening-C19.csv`. PDFs in `docs/pdf/`: all three present with matching sha256 prefixes (research R1).
Per-candidate verification table: `specs/rp-111-c19-r2-evidence/verification.md`.

**Testing**: JSON parses; recomputed sha256 equals recorded; note has 4 sentences or fewer; one screening row per
candidate; other reasons and claim-level fields unchanged by RP-111; `ctest --preset windows-msvc-release -R
"^(governance|docs)\."` unaffected.

**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper,
owner rule 2026-12-03); PDFs in the shared gitignored cache `C:/GIT/MidiGenesis/docs/pdf/`. On a keyed OpenAlex HTTP 429
the worker uses Crossref, DataCite, the arXiv API or Europe PMC (never keyless OpenAlex) and logs the 429.

**Project Type**: research evidence record.

**Performance Goals**: at most 20 registry calls; no PDF fetch expected.

**Constraints**: lawful open access only; quotes under 15 words; writes limited to the three lit files and this feature
directory; `.specify/feature.json` persist step skipped; wait for "proceed"; re-read `lit/C19.json` before editing and
edit only C19-R2.

**Scale/Scope**: 3 candidates; 1 reason; 1 argument note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: no product build (doc/research-only rule) |
| II Offline core / VII privacy | PASS: outbound only to scholarly registries; key only as a header |
| V Evidence-backed delivery | PASS (adapted): identity, hash and locator read by this worker; merged entries not counted until re-review |
| VI Honest claims | PASS: contrary validity evidence merged and conceded; "possible overlap, not proof" kept |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Research lead boundary | PASS: no src/, CMake, presets, tests, MG IDs |

Post-design re-check (after Phase 1): PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-111-c19-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c19-r2-merge.md
├── checklists/requirements.md, checklists/evidence.md
├── verification.md      (created at implement)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C19.json              reason C19-R2: links[], contrary[], argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C19.jsonl  appended lookup lines tagged RP-111
docs/lab/paper/evidence/literature/screening-C19.csv     appended screening rows (reason starts "RP-111:")
docs/pdf/                                cached PDFs (read only)
docs/lab/paper/evidence/literature/candidates/scout-eval/C19-R2-offscope.json, scout-contra/C19.json   inputs (read only)
```

**Structure Decision**: reuse the worker-brief schema and the umbrella contract
(`specs/rp-001-evidence-round2/contracts/reason-evidence.md`), adding `revision`, `merged_from`, `music_domain` and a
`verification` block.

## Complexity Tracking

None.
