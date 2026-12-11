# Data model: Test-to-requirement mapping file and JUnit adapter

## Mapping file (`manual/trace/test-map.tsv`)
- Line 1: `# version N` (N goes up only when the columns change).
- Columns: configuration, test name, assertion id or `-`, requirement ids (comma-separated, MG-1171 id form), note.
- Rules: the triple (configuration, test name, assertion id) with one requirement id appears once; every requirement
  id exists in the manual.

## Run pointer (`manual/trace/run.txt`)
- One line: the CI run id.

## Run record (from the run's manifest summary)
- run id, revision, configuration, tool version, shard, attempt, exit status, artifact digest.

## Test result
- key, outcome (passed, failed, skipped, disabled, retried, unknown), run record.

## Coverage status per mapped key
- passed, failed, skipped, disabled, retried, unknown, unavailable, stale (with run revision, built commit and commits
  behind).

## Trace finding
- Notices (never failures): unmapped-test, no-run, no-artifacts.
- source (map line or result file), kind (unknown-key, unknown-id, duplicate-line, duplicate-result, mismatch,
  refused-file), plain message.
