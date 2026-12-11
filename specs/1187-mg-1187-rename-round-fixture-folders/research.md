# Research: Rename round fixture folders

Measured read-only on `c034e1d7c`. Holdout paths were pruned from every search.

## R1 - Classification and purpose names

Pin rule (spec Clarifications): a folder is pinned when a file in it is named by path in a registration path, a
tracked `*frozen.json`, a hash list that records the path with the hash, or recorded evidence a later check re-reads by
path. Searched: the six fixed registration paths of `tools/ledger/repath.cpp`, every tracked `*frozen.json`, every
`*.sha256` file and the paper deviation logs.

| Old entry | Files | Class | Reason | New name |
|---|---|---|---|---|
| `tests/fixtures/r6/` | 174 | pinned | named by `docs/lab/round6/experiments-r6.md` and both deviation logs; `manifest.json` hashes every file, README included; frozen experiments read it | stays |
| `r7/auto_trace` | 1 | move | no pin | `tests/fixtures/auto_trace` |
| `r7/corpus` | 136 | move | no pin (five synthetic `holdout.json` stand-ins included; its `standin/sealed.sha256` uses paths relative to its own folder, so it stays valid) | `tests/fixtures/corpus` |
| `r7/form_score` | 11 | move | no pin | `tests/fixtures/form_score` |
| `r7/lab` | 5 | move | no pin | `tests/fixtures/lab` |
| `r7/lab_attributes` | 4 | move | no pin | `tests/fixtures/lab_attributes` |
| `r7/plan` | 8 | move | no pin | `tests/fixtures/song_plan` (plain `plan` is too vague) |
| `r7/seam_table` | 1 | move | no pin | `tests/fixtures/seam_table` |
| `r7/smf` | 56 | move | no pin | `tests/fixtures/smf` |
| `r8/mg1074` | 2 | move | no pin | `tests/fixtures/professional_surface` |
| `round5/mg620` | 3 | move | no pin | `tests/fixtures/repair_variants` |
| `round5/pre-repair` | 3 | move | no pin | `tests/fixtures/pre_repair` |
| `r6_adherence` | 5 | move | no pin | `tests/fixtures/adherence` |
| `r6_campaign_guard.json` | 1 | move | no pin | `tests/fixtures/campaign_guard.json` |
| `r6_decompile_overlap` | 6 | move | no pin | `tests/fixtures/decompile_overlap` |
| `r6_export` | 2 | move | no pin | `tests/fixtures/export_bundle` |
| `r6_registry_report` | 4 | move | no pin | `tests/fixtures/registry_report` |
| `r6_screen` | 6 | move | no pin | `tests/fixtures/screen` |
| `r6_style_bands` | 2 | move | no pin | `tests/fixtures/style_bands` |
| `round5_journeys` | 13 | move | no pin | `tests/fixtures/journeys` |

None of the new names exists under `tests/fixtures/` today. If MG-1035 has merged a different name for the same
content before implementation, MG-1035's name is used and the change is noted in the map's feature column comment
in `evidence/`; the pin classification is re-run on the implementation base and any change is recorded there.

- Decision: the table above. Rationale: plain names of what each fixture holds; r6 must not move.
- Alternatives considered: moving r6 and rewriting its manifest (rejected: registration path and frozen hashes);
  keeping `r7/` as a parent with a new name (rejected: one extra level with no meaning).

## R2 - Readers

`git grep` for each old path finds readers in test CMake and C++ test code under `tests/`, `tools/evidence` (34
lines), `tools/repo_check`, `scripts/experiments` (8 lines, all naming `tests/fixtures/r6` and so unchanged),
`tests/fixtures/pins-manifest.json` (path rules), gated spec folders and dated docs. Some readers join a folder
variable with a sub-folder name, so the search also covers the bare sub-folder names (`smf`, `corpus`, `r6_screen`
and so on) inside `tests/`. Gated spec folders, dated docs and research docs are not edited (the map resolves them).

- Decision: repoint live readers only; prove completeness by the identical test list plus the targeted tests.

## R3 - Proof of identical content

`git ls-tree -r <rev> tests/fixtures` gives a blob hash per file. Before and after lists are compared by hash after
mapping old to new paths with the map rows: every hash must match.

## R4 - Commit shape

One move-only commit per old top folder (`r7`, `r8`, `round5`, the eight siblings together), then one reader commit,
so `git log --follow` keeps each file's history (content is unchanged, so rename detection is exact).
