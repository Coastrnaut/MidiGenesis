# Data model: MG-1035

## Archive row (read only, `tests/r6/recorded-archives.json`)
entry (`eNN`), file, sha256, bytes, files. 23 rows. Never edited.

## History proof (`evidence/history.txt`, one line per entry)
`<entry> commit=906c105f8 sha256=<ok|HASH> bytes=<n> paths=<n archive> parent_paths=<n> manifest=<same|DIFF> verdict`.
Rules: verdict OK only when sha256 and bytes equal the row, path sets equal and the manifest object is the same.
Failure words: `MISSING` (archive or parent folder absent), `HASH` (sha256 or size), `PATHS` (path sets differ),
`MANIFEST` (manifest object differs).

## Native fixture (writer output `<build>/r8-native/<name>/`)
Files: exactly the manifest's listed paths plus `manifest.json`. Writer data: path, bytes. Variants: `base`,
`lost-note` (mutant). Fault option: `--fault-after N` (write N files then fail).
State: absent -> written (exit 0) | failed (exit != 0, folder removed).

## Retirement mapping (`evidence/retirement-mapping.tsv`)
`entry  archive  native_fixture  proof_tests  status  reason`. E07 row status `proposed` (prune at X06); the other 22
rows status `open` with reason `not converted (pilot); pinned by tests/fixtures/pins-manifest.json`.

## Mutation group (`evidence/mutation-groups.txt`)
Group = case id prefix before `-inv-N` or the `-base` id; per case: the `--case-alias A=B` names and the default case
set of the program; retained = every named case file present in the native folder.

## Cost sample (`evidence/cost-samples.tsv`)
`form  run  wall_ms  disk_bytes  source_bytes  verdict`; 5 rows per form (archive, native).
