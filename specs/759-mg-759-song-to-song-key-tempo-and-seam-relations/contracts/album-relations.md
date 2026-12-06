# Contract: album relations (MG-759)

- `midigenesis_ws studio album relations [--plan FILE] --json` (also through midigenesis_studio_core): studio
  envelope; result = RelationsReport (data-model.md); `outcome` pass|fail|measured|not_applicable; invalid plan ->
  validation class (exit 5) with the `ws.album.relations.*` code; unreadable file -> io class (3).
- Library (mg_core, Qt-free): `composer::parseRelationPlan`, `validateRelationPlan`, `defaultRelationPlan`,
  `relationPlanToJson`; `analysis::measurePair`, `analysis::measureSeam`, `analysis::relationsReport`,
  `relationsReportToJson`.
- Album JSON gains optional `relations` (written only when set).
