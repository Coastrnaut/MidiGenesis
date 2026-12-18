# Research: MG-3535 source-register corrections

Each row gives the field, what is wrong today and the corrected text. Every corrected text ends with the correction
note. Evidence: docs/lab/engineering/release/packaging.md section 4 (OD-1, OD-2, OD-5); `ctest -N` lists
governance.distribution and governance.release_docs; scripts/distribution_check.py and scripts/release_docs_check.py
no longer exist (ported to mg_repo_check by MG-856); specs/407-mg-407-render-architecture/research.md records
QRhiWidget as S429, research only; no registered test checks "compiles without QRhi headers".

| Record | Field | Wrong today | Corrected text |
|--------|-------|-------------|----------------|
| S170 | decision | OD-2 "open" | Keep deploying the unmodified CRT DLLs app-locally: the VC++ runtime claim (DC-06) was settled by owner decision OD-2 on 2026-11-30, "verify, then ship", against the distributable-code list (S200). Corrected by MG-3535 (2026-12-18): this record called OD-2 open; the owner decided it on 2026-11-30 (packaging.md section 4). |
| S171 | decision | retired script; OD-1 "open" | Keep Qt and FFmpeg as separate unmodified DLLs and state relinking and source locations in the notices (checked by governance.distribution); the corresponding-source mechanism is owner decision OD-1, a written offer with requests through an issue in the GitHub repository. Corrected by MG-3535 (2026-12-18): the check was scripts/distribution_check.py, ported to mg_repo_check distribution (MG-856), and OD-1 is decided (packaging.md section 4), not open. |
| S172 | decision | OD-5 "open" | Record LM Studio/Qwen as a user-side service (DC-14, not shipped); the user-docs licence wording is owner decision OD-5, decided 2026-11-30: Qwen is named as the tested example with its model-card licence (S201). Corrected by MG-3535 (2026-12-18): this record called OD-5 open; it was decided on 2026-11-30 (packaging.md section 4). |
| S431 | limitations | sensitivity unstated | (existing text) + " The sensitivity of the prediction to where M operators are placed was not studied; it is an open method question of the MG-314 baseline and is stated here as a limit. Corrected by MG-3535 (2026-12-18): the limit was missing (RP-692)." |
| S453 | test | "MG-407 ADR" and a build check that exist under no name | No automated test: QRhiWidget is research-only in the MG-407 render decision (specs/407-mg-407-render-architecture, recorded there as S429), and the piano roll's raster path is covered by core.pianoroll_render_fallback. Corrected by MG-3535 (2026-12-18): the old text named an ADR and a build check that do not exist by name. |
| S971 | test | retired scripts/release_docs_check.py | governance.release_docs (OD-2 'verify, then ship' stated); review of docs/lab/engineering/release/packaging.md section 4. Corrected by MG-3535 (2026-12-18): the check was scripts/release_docs_check.py, ported to mg_repo_check release-docs. |

## Decisions

- **Decision**: the reason lives in the corrected field. **Rationale**: the record format has no correction field,
  and the reader (helpers/source_register.h) would need a code change for a new one. **Alternatives**: a separate
  corrections table (rejected: a second place to read).
- **Decision**: categories stay (legal-license, hci, api-spec). **Rationale**: RP-692's categories (owner decision,
  method note, deferred, research-only, tooling) describe the stated status, which the corrected fields now carry;
  each category value is still right for its source.
- **Decision**: S170 keeps its "verification_level" and claim; only the decision moves. Same for the others.
- **Hash consumers**: `git grep` finds no committed sha256 of sources.jsonl or source-register.md outside the
  register's own header and test fixtures; the checks recompute from the files.
