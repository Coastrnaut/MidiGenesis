# Implementation Plan: Evidence C15-R2 (RP-095)

**Branch**: `research/paper` (Spec Kit dir `rp-095-c15-r2-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-095-c15-r2-evidence/spec.md`

## Summary

Verify the single scout-theory candidate for C15-R2 (Richards 2016, film main themes, MTO 22(1)) against registry
identity, the cached open-access PDF and its locator; merge it into C15-R2 `links` as an indirect link limited to the
reason's measurability clause, with `revision: 3`, `merged_from: "scout-theory"` and `music_domain: true`, else drop
and log; then check the argument note (at most 4 sentences) still follows from the counted links and keeps the
concessions (recurrence is not development; inexact-pattern detection has false positives). Research only; no native
build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST (plain User-Agent) for doi:10.30535/mto.22.1.3; OpenAlex (bearer header from
`openalex_key`, never printed) for the OpenAlex ID; cached PDF `docs/pdf/richards2016-mto-film-themes.pdf` (pre-check
2026-12-03: sha256 matches)
**Storage**: `docs/lab/paper/evidence/literature/C15.json`, `lit/search-log-C15.jsonl`, `lit/screening-C15.csv` (only files written)
**Testing**: JSON parses; merged item fields present; note sentence count <= 4; recomputed sha256 equals recorded;
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (1 candidate; <= 3 registry calls)
**Constraints**: open access only; quotes < 15 words; no git writes; `.specify/feature.json` untouched; writes wait for
"proceed" and re-read `lit/C15.json`; RP-094/096/097 edit the same files, so edits are serialized and touch only
C15-R2
**Scale/Scope**: 1 reason, 1 candidate, 3 counted links unchanged (3 direct)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to Crossref/OpenAlex; key only as a header |
| Evidence-backed delivery | PASS: candidate merged only after identity, hash and locator checks; failures logged |
| Honest claims | PASS: merged item uncounted until re-review; entailment limited to measurability |
| License / provenance | PASS: PDF in gitignored `docs/pdf/` with sha256; quotes < 15 words |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-095-c15-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C15.json              C15-R2.links (+Richards), C15-R2.argument_note (only if needed)
docs/lab/paper/evidence/literature/search-log-C15.jsonl  verification queries tagged RP-095
docs/lab/paper/evidence/literature/screening-C15.csv     1 candidate decision (claim_reason C15-R2)
docs/pdf/richards2016-mto-film-themes.pdf   read only
```

**Structure Decision**: Reuse the umbrella data model and contract; per-candidate merge contract in
`contracts/merge-record.md`. Audit trace tables stay in this feature directory.

## Complexity Tracking

None.
