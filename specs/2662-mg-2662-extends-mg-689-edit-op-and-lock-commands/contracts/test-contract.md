# Contract: MG-2662 checks (no product interface change)

- `mg_core_tests r6_studio_edit_check mg2662 <docs/cli/schema/edit-ops.schema.json>` prints `r6_studio_edit_check: OK` only when every case of data-model.md holds.
- CTest names: `core.mg2662_edit_routes_refuse_alike` (runs the routes cases) and `core.mg2662_edit_sibling_intact` (runs the sibling and stale cases); both run the same mode with a case filter argument `routes` or `sibling`.
- The `studio edit apply` and `studio lock` contracts of specs/689-mg-689-edit-op-and-lock-commands/contracts/studio-edit.md are unchanged.
