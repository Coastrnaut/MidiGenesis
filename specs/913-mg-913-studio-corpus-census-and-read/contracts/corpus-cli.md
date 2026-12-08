# Contract: `studio corpus census|read|attributes|taxonomy|holdout-verify` (MG-913)

Studio family `mg.studio.cli/1`; both hosts. Songless; side effect `read` (census --out and taxonomy --json-out/--md write
only the named files). Base revision `none`. All options take values unless marked flag. Defaults are relative to
`--root` (default `.`). Output is the envelope `result`, sorted keys, repository-relative paths only.

| command | options | result |
|---|---|---|
| corpus census | --root, --sources, --out FILE, --check FILE, --overwrite (flag) | the census document; with --check also `outcome` equal/differs and `differing_keys`; with --out `written` {name, sha256} |
| corpus read | --root, --sources, --kind K, --source ID | {schema `mg.corpus.records/1`, count, records} |
| corpus attributes | --root, --sources | {schema `mg.corpus.attributes/1`, outcome equal/differs, reasons, sidecars [{file, sha256_lf, pin, rows}]} |
| corpus taxonomy | --root, --sources, --registry, --p1 FILE\|none, --json-out OUT, --md OUT, --check (flag), --overwrite (flag) | the taxonomy document; with --check `outcome` equal/differs and `differing_files`; with --json-out/--md `written` [{name, sha256}] |
| corpus holdout-verify | --root | the holdout_check document (outcome one of seven verdicts) |

Envelope extras: census, taxonomy and records results carry their corpus.py schema strings; checks add `outcome`
without changing the document keys.

## Exit codes

| exit | codes |
|---|---|
| 0 | ok (checks report outcome) |
| 2 | studio.usage.corpus (unknown option value, --write given, --check with --out) |
| 3 | studio.io.corpus (unreadable file, git unavailable for holdout-verify after an unseal record) |
| 4 | studio.parse.corpus (a JSON file that does not parse) |
| 5 | studio.validation.corpus.source (unknown kind, duplicated id, missing path, wrong schema), studio.validation.corpus.conflict, studio.validation.corpus.unredacted, studio.validation.corpus.holdout_record (malformed seal record) |
| 7 | studio.refused.corpus.holdout_path (root or path naming the holdout or its backup), studio.output.exists |

Known option difference: corpus.py `taxonomy --json OUT` is `corpus taxonomy --json-out OUT`, because `--json` is the
studio's envelope flag on every command (implementation-time correction, 2026-12-07).
