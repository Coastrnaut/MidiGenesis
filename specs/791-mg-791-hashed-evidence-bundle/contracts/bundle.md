# Contract: evidence.py bundle and verify

```
python -I scripts/experiments/evidence.py bundle <run-dir> [--out FILE]
python -I scripts/experiments/evidence.py verify <bundle.zip>
```

| Exit | Meaning |
|---|---|
| 0 | the command did its job; `bundle` prints the manifest summary (`outcome` `bundled`, `content_root`, `environment_root`, `files`), `verify` prints the verify result (`outcome` `verified` or `bundle_mismatch`) |
| 2 | usage (missing argument) |
| 3 | io: run folder missing, not a folder or empty; bundle missing or not a zip |
| 5 | validation: zip without `bundle-manifest.json`, or the manifest is not the schema |

## Zip layout

```
bundle-manifest.json
content/<run-folder path>            canonical form
environment/environment.json
environment/raw/<run-folder path>    whole-file environment files and raw copies
```

All entries sorted by UTF-8 name, dated 1980-01-01 00:00:00, permissions 0644, stored.

## Whole-file environment files

`run.log`, `journal.jsonl`, `resume.json`, `selfcheck-probe.json` (at any depth of the run folder). Never bundle input:
`bundle.zip`, `bundle-manifest.json`, `*.tmp`.

## Volatile keys (removed from content JSON at any depth)

`started_utc`, `ended_utc`, `utc`, `timestamp`, `duration_s`, `duration_ms`, `elapsed_s`, `elapsed_ms`, `host`,
`hostname`, `pid`, `cwd`, `binary_sha256_informational`, `envelope_sha256`, `manifest_sha256`, `samples`,
`achieved_interval_ms`, `bound_sweeps`.

Also removed: any JSON string matching an ISO 8601 UTC time (`\d{4}-\d\d-\d\dT\d\d:\d\d(:\d\d)?(\.\d+)?(Z|[+-]\d\d:?\d\d)`)
or an absolute path (`[A-Za-z]:[\\/]`, `\\\\`, or a leading `/` followed by a letter); in a list the element is removed.
In text files these patterns are replaced by `<utc>` and `<path>`.

## Canonical form

- `.json`: parsed, volatile values removed, floats rounded to 12 significant digits, `json.dumps(sort_keys=True,
  indent=2, ensure_ascii=False)` plus LF.
- `.jsonl`: per line the same with compact separators.
- other UTF-8 text: CRLF to LF, patterns replaced.
- not UTF-8: bytes unchanged.
