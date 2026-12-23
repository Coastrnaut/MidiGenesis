# Contract: `mg_evidence record-scan` (MG-1324)

```text
mg_evidence record-scan <record file or folder> [--personal FILE] [--account NAME] [--computer NAME] [--json]
```

Read-only. Writes nothing, starts no program, opens no connection. `--account`/`--computer` replace the operating
system's names (for planted tests); they cannot be empty (usage error), so no option turns a check off.

## Exit codes (cli.h table)

| Exit | Code | When |
|------|------|------|
| 0 | - | every file read, 0 hits |
| 5 | `evidence.record_scan.hits` | at least one hit |
| 2 | `evidence.usage` | missing record argument, empty `--account`/`--computer`, personal entry under 3 characters |
| 7 | `evidence.record_scan.input` | record, an entry under it or the personal list missing or unreadable; empty folder |
| 7 | `evidence.record_scan.compressed` | compressed archive, compressed or zip64 zip entry |
| 7 | `evidence.record_scan.repository` | a `.git` folder under the record |

The error message names the entry (relative path) only, never file contents.

## Text output

Hits (exit 5), one per line, sorted by file, line, kind, then the summary:

```text
run-3/transcript.jsonl:14: request_id
run-3/notes.md:2: absolute_path
run-3/bundle.zip!cells/c1.json:7: key
record scan: 12 files, 3 hits (key 1, request_id 1, absolute_path 1, personal 0)
```

Clean (exit 0): `record scan: 12 files, 0 hits (account name checked, computer name checked, personal list 4)`.

## JSON output

The cli.h envelope `mg.evidence.cli/1` (tools/evidence/cli.cpp: an `Outcome` with a result prints `ok: true` and its
result whatever its exit). On exit 0 and exit 5 the result is the `mg.evidence.record_scan/1` object of data-model.md;
the exit code (5) is what says "hits", so a script reads both. Exit 2 and 7 are the usual error envelope.

## Kinds

| Kind | Matches | Never matches |
|------|---------|---------------|
| key | secret-like rule (secret.h) on text; `...key/token/password/secret` field or `name=`/`name:` with a string value of 8+ characters | 40/64 lower-case hex digests; booleans, numbers, null, empty or short values |
| request_id | `req_`/`msg_` + 16 or more letters/digits; value of `request-id`, `x-request-id`, `request_id` | cell ids, run ids |
| absolute_path | `X:\`, `X:/`, `\\host\`, `/home/`, `/Users/`, `/root/`, `/mnt/x/`, `/x/` + path part | URLs, relative paths |
| personal | account name, computer name (whole word, case-insensitive, >= 3 chars), e-mail, personal-list entries | substrings inside longer words |
