# Data model: record leak scan (MG-1324)

## Hit

| Field | Type | Rule |
|-------|------|------|
| file | string | path relative to the scanned folder, `/` separators; for a zip entry `<zip>!<entry>` |
| line | integer >= 1 | 1-based line (bytes split at LF) |
| kind | enum | `key`, `request_id`, `absolute_path`, `personal` |

No field holds the matched text. One hit per (file, line, kind).

## Scan result (`mg.evidence.record_scan/1`)

| Field | Type | Rule |
|-------|------|------|
| schema | string | `mg.evidence.record_scan/1` |
| files | integer | regular files plus zip entries read |
| hits | integer | number of Hit rows |
| by_kind | object | count per kind, all four keys present |
| account_name | string | `checked`, `short` or `unavailable` (never the name) |
| computer_name | string | `checked`, `short` or `unavailable` |
| personal_list | integer | number of entries used (0 when no list) |
| findings | list of Hit | sorted by file, line, kind |

## Inputs

- Record: a file or a folder; a folder must hold at least one regular file; no `.git` folder under it.
- Personal list: UTF-8 text, one entry per line, blank and `#` lines ignored; entries shorter than 3 characters are a
  usage error (exit 2) so a list cannot flag every line by mistake.

## States

The command is stateless: no file is written, nothing is remembered between runs.
