# Quickstart: MG-4256

Build `mg_core_tests`, then run `ctest --preset agent-ninja-release -R "mg4256|mg4109|stage_register_fix|legacy_import|local_share"`.

- `backlog.mg_4256.draft_in_one_step`: the refused, failed and good cases of the register fix, the plan with locks and the import, and the order of a paid run.
- `backlog.mg_4256.branch_places`: the list of [contracts/places.md](contracts/places.md).
- `backlog.mg_4256.branch_places_planted`: the same check over a small copy with one more place; it must fail.
