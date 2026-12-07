# Implementation Plan: Evidence C15-R3 (RP-096)

**Branch**: `research/paper` (Spec Kit dir `rp-096-c15-r3-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-096-c15-r3-evidence/spec.md`

## Summary

Verify the two scout-theory candidates for C15-R3 (Richards 2016 film themes, MTO; van Balen et al. 2013 chorus
features, ISMIR) against registry identity, the cached open-access PDF and its locator; merge each that passes into
C15-R3 `links` as indirect, with `revision: 3`, `merged_from: "scout-theory"` and `music_domain: true`, else drop and
log; confirm the argument note keeps the reviewer's "one unconstrained generator" wording and the concession that
structure tokens did not guarantee realised structure; narrow `revised_text` to the studied generator family with a
dated `wording_log` entry (lead decision 2026-12-03). Research only; no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST for doi:10.30535/mto.22.1.3; DataCite or OpenAlex for the Zenodo DOI
10.5281/zenodo.1415623 (Zenodo DOIs are DataCite-registered, not Crossref); OpenAlex bearer header from
`openalex_key` (never printed); cached PDFs `richards2016-mto-film-themes.pdf` and `vanbalen2013-ismir-chorus.pdf` in
`docs/pdf/` (pre-check 2026-12-03: both sha256 match)
**Storage**: `docs/lab/paper/evidence/literature/C15.json`, `lit/search-log-C15.jsonl`, `lit/screening-C15.csv` (only files written)
**Testing**: JSON parses; merged item fields present; note sentence count <= 4; hashes recomputed;
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (2 candidates; <= 6 registry calls)
**Constraints**: open access only; quotes < 15 words; no git writes; `.specify/feature.json` untouched; writes wait for
"proceed" and re-read `lit/C15.json`; edits touch only C15-R3; `revised_text` narrowed by lead decision
**Scale/Scope**: 1 reason, 2 candidates, 3 counted links unchanged (3 direct)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to Crossref/DataCite/OpenAlex; key only as a header |
| Evidence-backed delivery | PASS: candidates merged only after identity, hash and locator checks; failures logged |
| Honest claims | PASS: merged items uncounted until re-review; audio-only and correlational limits stated |
| License / provenance | PASS: PDFs in gitignored `docs/pdf/` with sha256; quotes < 15 words |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-096-c15-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C15.json              C15-R3.links (+Richards, +van Balen), C15-R3.argument_note (only if needed)
docs/lab/paper/evidence/literature/search-log-C15.jsonl  verification queries tagged RP-096
docs/lab/paper/evidence/literature/screening-C15.csv     2 candidate decisions (claim_reason C15-R3)
docs/pdf/richards2016-mto-film-themes.pdf, vanbalen2013-ismir-chorus.pdf   read only
```

**Structure Decision**: Reuse the umbrella data model and contract; per-candidate merge contract in
`contracts/merge-record.md`. Audit trace tables stay in this feature directory.

## Complexity Tracking

None.
