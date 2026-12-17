# Data Model: MG-3673

## LaneTake (chart document)
- `empty` (bool, new): true for `TAKE LANE preserve [order ...] empty`. When true, `notes` is empty and `preserveEdges` is true.
- Validation: only in CHART 3 or later, only with `preserve`, and no note groups after `empty`.

## chart-write request (additions)
- `empty` (bool, optional): when true, `notes` must be empty or absent; `boundary_policy` must be `preserve` with `locked_notes` and `scope_sha256`; `source` must be CHART 3 or later.

## chart-write result (additions)
- `emptied` (list, only for empty writes): `{index (from 1), start, duration, pitch, velocity}` for every removed note, in extraction order.
- `note_count`: 0 for empty writes.
