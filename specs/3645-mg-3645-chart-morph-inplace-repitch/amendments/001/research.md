# Research: MG-3645 amendment 001

## R1. A fixed baseline, not a forward-moving one

- **Decision**: keep the 3dfe8f526 snapshot as tests/catalog/metadata-baseline.json and never regenerate it. The check
  runs `compareCatalogMetadata(baseline, committed, migrations)`.
- **Rationale**: the live-against-committed check cannot see a change once the snapshot is regenerated in the same
  commit, which is how 8ed8996b1 passed. A fixed reference cannot be regenerated away.
- **Alternatives considered**:
  - A class-only table. Rejected: the rg_hemiola unit and integer changes would still be missed.
  - Reading git history in the test. Rejected: tests must not depend on git.

## R2. Checking `from` and `to` on class rows

- **Decision**: for every row with `kind: class`, `from` must equal the baseline class and `to` must equal the
  committed class.
- **Rationale**: this makes the rows an accurate record, not just a waiver.

## R3. The refusal in metadata-write

- **Decision**: before writing, compute `compareCatalogMetadata(baseline, live, migrations)`. If any change has no
  row, print each one and exit 1 without writing.
- **Rationale**: this stops the hidden change at the moment the snapshot is regenerated (FR-005).

## R4. The rows

| Rows | Commit | Count |
|------|--------|-------|
| Class rows from the class difference between the baseline and today's snapshot | 8ed8996b1 | 18 other, 10 selector and 1 action, each moved to profile |
| `rg_hemiola.variant` unit and integer rows | c4667ddb0 | 2 |

The commit for each row is the first commit whose snapshot shows the change. The rows were checked against each
commit's snapshot (`git show <rev>:tests/catalog/metadata.json`).
