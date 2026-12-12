# Contract: findings repair (MG-1057), include/midigenesis/shell/findings_repair.h

- `std::string songHash(const Composition&)` - sha256 hex of the compact song JSON.
- `RepairResult requestRepair(const Composition& song, const analysis::Finding& f)` - builds, checks, returns;
  never modifies `song`.
- `RepairResult checkRepairScope(const Composition& original, const Composition& proposed, const analysis::Finding& f)`
  - scope check only (lock check included), for caller-made copies.
- `Json toJson(const RepairResult&)` - `{status, code, violated_locks, scope_change, original_hash, repaired_hash, diff}`.
- Order of refusal checks: unavailable (no preview) → no_target (no note id) → build copy → no_change → locked →
  outside_scope.
