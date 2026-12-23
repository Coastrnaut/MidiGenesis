# Data model: record leak scan (MG-1324)

## Hit

| Field | Type | Rule |
|-------|------|------|
| file | string | path relative to the scanned folder, `/` separators; for a zip entry `<zip>!<entry>` |
| line | integer >= 0 | 1-based line (split at LF); 0 for the name of the file or folder itself |
| kind | enum | `key`, `request_id`, `absolute_path`, `personal` |

No field holds the matched text. One hit per (file, line, kind). In `file` a name that holds a leak is `[hidden name <n>]`.

## Part not checked

| Field | Type | Rule |
|-------|------|------|
| file | string | as in Hit |
| reason | enum | `unreadable`, `link`, `compressed`, `encoding`, `format` (contracts/record-scan.md) |

## Scan result (`mg.evidence.record_scan/1`)

| Field | Type | Rule |
|-------|------|------|
| schema | string | `mg.evidence.record_scan/1` |
| verdict | enum | `not_complete` when `not_checked` has a row, else `hits` when there is a hit, else `clean` |
| files | integer | files plus zip entries read completely |
| hits | integer | number of Hit rows |
| by_kind | object | count per kind, all four keys present |
| account_name | string | `checked`, `short` or `unavailable` (never the name) |
| computer_name | string | `checked`, `short` or `unavailable` |
| personal_list | integer | number of entries used (0 when no list) |
| findings | list of Hit | sorted by file, line, kind |
| not_checked | list of parts not checked | sorted by file, reason; empty when everything was read |

## Inputs

- Record: a file or a folder; a folder must hold at least one entry that is not a folder; no `.git` folder under it.
- Personal list: UTF-8 or UTF-16 text with or without a byte order mark, one entry per line, blank and `#` lines ignored; entries shorter than 3 characters are a
  usage error (exit 2) so a list cannot flag every line by mistake.

## States

The command is stateless: no file is written, nothing is remembered between runs.
