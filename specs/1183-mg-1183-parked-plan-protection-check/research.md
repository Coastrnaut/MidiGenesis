# Research: MG-1183

## R1. Spec folder names are not unique by number
- Finding: numbers 1112-1116 each hold two folders (for example `1112-mg-1031b-glued-key-boundary` and
  `1112-mg-1112-generated-outputs-out-of-docs`).
- **Decision**: protected rows use the full folder name of the protected feature (`specs/1112-mg-1112-...`), never a
  number prefix; the other folder of the same number is not protected by this feature.

## R2. DV handles in backlog.md
- Finding: backlog.md names the handles as one range `DV-01..DV-12` (lines 63, 117, 342), not twelve table rows.
- **Decision**: the row-set check passes when the string `DV-01..DV-12` is present in backlog.md, or when each of
  `DV-01` .. `DV-12` is present; either form counts as 12 of 12 (SC-002).

## R3. Not-yet-created folders
- Finding: of MG-1171..1183 only the 1183 folder exists at this base.
- **Decision**: a parked id with no folder is listed as `id:MG-NNNN` (kind `pending-folder`); the check fails once a
  folder `specs/NNNN-mg-NNNN-*` exists and is not on the list (FR-004).

## R4. Steer source
- **Decision**: read `docs/lab/engineering/steer.md` from commit 3294afcef through git objects and look for the
  section 11 heading line (plain string `## 11`); an unreachable commit or missing heading fails.

## R5. Lists read
- Wave lists `tests/fixtures/r8_waves/*.tsv` (absent at this base: zero rows, pass) and
  `specs/1099-mg-1099-documentation-consolidation-below-40-docs/disposition-list.tsv` (if present). Disposition words
  matched exactly: `retire`, `merge`, `move`, `archive`.

## R6. Parent folder rule
- **Decision**: a wave path P touches protected path Q when Q equals P or Q starts with P followed by `/`.
