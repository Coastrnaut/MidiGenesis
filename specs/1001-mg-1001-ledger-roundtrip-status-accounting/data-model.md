# Data model: MG-1001

Feature record (new optional fields):
- `successor`: string, canonical MG id of another ledger feature (not the feature itself).
- `retired`: string, non-empty retirement reason.
Later-id ordering: parsed from `scope`: `Later-id ordering (kept out of the Dependency line): MG-a[, MG-b...]`.
- each id canonical, in the ledger, not the feature itself; no cycle through predecessors + enforced ordering edges.
- soft edge (FR-016): the scope names the id as `MG-x (soft`; it is enforced unless its predecessor already waits on
  the feature (predecessors + hard edges + earlier enforced soft edges), then it is not enforced and not a cycle.
- a `pass` feature needs every ordering id in `pass` (no divergence exception).
Stale-ledger state: per ledger path, SHA-256 of the bytes read by loadLedger; MG_LEDGER_EXPECT_SHA256 (64 hex).
Round8 split: records[0..baseline_count) ids <= MG-993; records[baseline_count..) ids >= first_id (MG-1000);
baseline_count == count(ids <= MG-993).
Report: summary rows `features superseded N`, `features retired N` (only when N > 0); table
`| ID | Feature | Own state | Successor | Retirement |` with own state written `<state> (original)`.
