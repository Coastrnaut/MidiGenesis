# Contract: NE5' Q10 subcommands

Endpoint: the MG-1148 NE5' program (working name `mg_oracle_ne5`). MG-1149 adds three subcommands. All paths are
given explicitly; the program reads nothing else and opens no network connection.

## `freeze`

```text
mg_oracle_ne5 freeze --rule <q10-rule-v2.md> --cases <q10-cases-v2.md> --out <record.json>
```

Writes the frozen version record (contracts/q10-reports.md) with create-new semantics. Exit 0 on success, 7 on a
refusal.
Refusals: `ne5.freeze.exists` (record file present; never overwritten), `ne5.input.unreadable`, `ne5.path.forbidden`.

## `q10` (one song)

```text
mg_oracle_ne5 q10 --frozen <record.json> --rule <file> --cases <file> --case <case-dir> --out <new-dir>
```

Order: (1) version check against the frozen record before any song file is opened; (2) path checks; (3) multiset of
the SMF (MG-1148); (4) record check, rebuild, sidecar check, classification; (5) writes `song-report.json` and the
MG-1148 multiset files into `<new-dir>` (which must not exist). Console: one line `ne5 q10 <song_id> written
<path>` with no class, flag or count. Exit 0 when the report was written (whatever Q10 is); 7 on refusal.

## `set` (pilot, main or fixture suite)

```text
mg_oracle_ne5 set --frozen <record.json> --rule <file> --cases <file> --set <file.set> --cases-root <dir> --out <new-dir>
```

Runs `q10` for every cell, then writes `set-report.json` (per-arm counts, pilot verdict, sensitivity membership). The
console prints only `ne5 set <set_id> written <path>` (Q sealing: no per-arm counts on the console). Exit 0 when the
set report was written; 7 on refusal.

## `check` (expectation comparison, used by the test)

```text
mg_oracle_ne5 check --expected <expected.tsv> --cases-file <q10-cases-v2.md> --results <dir> [--results <dir> ...]
```

Refuses `ne5.expect.source_mismatch` when the sha256 recorded in the expectation file differs from the case file's.
Compares each expected row with the song or set report in the result folders. Console: `ne5 check PASS <n>/<n>` or
`ne5 check FAIL <mismatches> mismatches` followed by one line per mismatching id with the expected and actual field
values (fixture rows only; fixtures are not study cells, so this does not break Q sealing). Exit 0 iff no mismatch; 5 when any row mismatches; 7 on refusal.

## Exit codes (MG-1023 table)

0 success; 5 fail (`check` mismatch); 7 refusal (every code below); 2 usage (unknown or missing argument); 1
internal error only.

## Refusal codes (stderr, one line `<code>: <detail>`, exit 7)

| Code | When |
|---|---|
| `ne5.version.changed_binary` | own identity hash ≠ frozen record's `endpoint_hash` |
| `ne5.version.changed_rule` | sha256 of `--rule` ≠ record's `rule_sha256` (names the file) |
| `ne5.version.changed_cases` | sha256 of `--cases` ≠ record's `cases_sha256` (names the file) |
| `ne5.version.no_record` | `--frozen` missing or unreadable |
| `ne5.freeze.exists` | freeze target exists |
| `ne5.out.exists` | output folder exists (no overwrite) |
| `ne5.path.forbidden` | an input or output path has a component `MidiGenesis-out` or `r6-holdout` |
| `ne5.input.unreadable` | a named input file cannot be read |
| `ne5.bounds` | more than 64 windows, 100 000 notes or transform depth 32 in one song |
| `ne5.expect.source_mismatch` | expectation file sha256 ≠ case file sha256 |

Record defects inside a song are not refusals: they are Q10 failures in the song report.
