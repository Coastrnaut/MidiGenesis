# Implementation Plan: Evidence C20-R2 (a fixed shared data and evaluation interface isolates a swapped component)

**Branch**: `research/paper` (Spec Kit dir `rp-115-c20-r2-evidence`; ledger RP-115) | **Date**: 2026-12-03 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-115-c20-r2-evidence/spec.md`

## Summary

C20-R2 has 2 counted links (mir_eval, Musgrave et al.) and is the only C20 reason below the 3-link target. Verify the
two scout-repro candidates (mirdata, ISMIR 2019; Six et al., TISMIR 2018), merge those whose locators show that data,
loader or setup differences confounded music-computing comparisons (both direct under the C20 rule, `music_domain:
true`), and state in each entailment which half of the reason it supports. If fewer than 3 supporting links remain,
run at least 6 RP-115 queries for a further fixed-interface study. Rewrite the note (revision 3) naming which links
carry "isolates" and which only the confound, and keep the concession that a fixed interface fixes its own design
choices and dataset biases. Research only; implementation waits for "proceed".

## Technical Context

**Language/Version**: none to build. Python 3 stdlib (`python -I`) for JSON/JSONL/CSV edits; scratch scripts in
`.../scratchpad/sk-c20/`.

**Primary Dependencies**: OpenAlex (bearer key from `openalex_key`, never printed; per-page at most 10); DataCite/Zenodo
for doi:10.5281/zenodo.3527749; Crossref for doi:10.5334/tismir.4; `pdftotext`.

**Storage**: `lit/C20.json` (C20-R2 object only), `lit/search-log-C20.jsonl`, `lit/screening-C20.csv`; PDFs in
`docs/pdf/` (both present); audit table `specs/rp-115-c20-r2-evidence/verification.md` (at implement).

**Testing**: JSON parses; sha256 match; note at most 4 sentences; one screening row per candidate; other reasons and
claim fields unchanged; governance/docs ctest subset unaffected.

**Target Platform**: the research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper; refreshed 2026-12-03).

**Project Type**: research evidence record.

**Performance Goals**: at most 25 registry calls (including the conditional search); fetches at least 3 s apart.

**Constraints**: open access only; quotes under 15 words; no padding; writes limited to three lit files and this
directory; `.specify/feature.json` persist skipped; edits serialized with RP-114/116/117 on the same file
(re-read `lit/C20.json` before each write and change only the C20-R2 object).

**Scale/Scope**: 2 candidates (plus up to a few search hits); 1 reason; 1 note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | N/A: research-only |
| II Offline core / VII privacy | PASS: scholarly registries only; key as header only |
| V Evidence-backed delivery | PASS (adapted): identity, hash and locator verified by this worker; merged not counted until re-review |
| VI Honest claims | PASS: confound-only evidence is labelled as such; isolation not overstated; shortfall reported, not padded |
| VII License/provenance | PASS: PDFs outside git with sha256; short quotes |
| Research lead boundary | PASS: no product files, no MG IDs |

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-115-c20-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/c20-r2-merge.md
├── checklists/requirements.md, checklists/evidence.md
├── verification.md      (created at implement)
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C20.json              reason C20-R2: links[], argument_note(+revision)
docs/lab/paper/evidence/literature/search-log-C20.jsonl  lines tagged RP-115
docs/lab/paper/evidence/literature/screening-C20.csv     rows with reason "RP-115: ..."
docs/lab/paper/evidence/literature/candidates/scout-repro/C20-R2.json   input (read only)
```

**Structure Decision**: umbrella contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md` plus `revision`,
`merged_from`, `music_domain`, `verification`.

## Complexity Tracking

None.
