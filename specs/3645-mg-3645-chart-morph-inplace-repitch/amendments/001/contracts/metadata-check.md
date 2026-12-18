# Contract: catalog_metadata_tool, additions in amendment 001

**metadata-check ROOT** keeps every existing problem line and adds these:

- `metadata: baseline tests/catalog/metadata-baseline.json missing or unreadable`. The check fails.
- `metadata: breaking against the baseline <kind> <id>[.<param>]: <detail>`. Printed once for each change between the
  baseline and the committed snapshot that has no row.
- `metadata: class row mismatch <id>: from <from> to <to>, baseline <b>, committed <c>`.

The summary line `metadata: N entries, schema S, P problems[, snapshot fresh and compatible]` is unchanged, and the
test's PASS regex is unchanged.

**metadata-write ROOT** prints `metadata-write: breaking against the baseline <kind> <id>...` and `metadata-write:
nothing written`, then exits 1, whenever a change has no row. Otherwise it behaves as before.

**metadata-selftest** adds three planted cases:

- a regenerated class change with no row: detected;
- the same change with a row: passes;
- a row whose `from` is wrong: detected.
