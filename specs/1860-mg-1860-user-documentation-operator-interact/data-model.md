# Data model: MG-1860

- **Coverage value** (`kind:value` in coverage-map.json): kinds `studio` (a studio catalog command id), `planned` (an MG
  id or R6-NNN), `none`, `legacy`, `mcp` (a reason key). Unchanged.
- **planned_commands** (map): studio command words -> planned id, used for experiment rows. Entries naming passed features
  are removed; the remaining entries name MG-805 and MG-806 (pending).
- **Ledger feature** (read only): `id`, `state`. A planned MG id must exist; it must not be `pass`.
- **Defects** (`AUDIT <kind> <detail>`): adds `planned_passed`; `unknown_command`, `bad_planned`, `stale_map`, `unmapped`
  and the others unchanged.
