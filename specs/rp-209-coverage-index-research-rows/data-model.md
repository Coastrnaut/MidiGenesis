# Data model: RP-209

| Entity | Fields | Rules |
|---|---|---|
| Index row | source_id, requirement, split_alias_of, canonical, disposition, acceptance, role, evidence_status, predecessors, start_label, owner_approval | 11 fields; unique id; requirement <= 12 words; code in {VFY A AC F N RP B D S RT} |
| Family | prefix (R19-, REG:, RP-, RT:), count | merged counts 40 / 102 / 232 / 50 |
| Residual disposition | residual, §7 table, home, view (agree / amend), reason | 19 rows |
