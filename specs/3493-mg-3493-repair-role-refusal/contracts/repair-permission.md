# Contract: repair permission (MG-3493)

- `RepairResult requestRepair(const Composition&, const analysis::Finding&, const RepairRequester&)`.
- Order: `repair.not_permitted` (role unknown or `proposesChanges == false`) -> then MG-1057's order unchanged.
- Two-argument `requestRepair` = requester "person": identical to today.

| Test | Program | Planted |
|------|---------|---------|
| backlog.mg3493.ac01 | mg_core_tests repair_permission_check ac01 | planted-open-check |
| backlog.mg3493.ac02 | mg_core_tests repair_permission_check ac02 | planted-closed-check |
