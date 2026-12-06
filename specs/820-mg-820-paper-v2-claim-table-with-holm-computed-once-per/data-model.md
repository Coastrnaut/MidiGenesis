# Data model: Paper v2 claim table

## Family table (`midigenesis.r6.family_table.v1`, family-table.json)

| Field | Type | Rule |
|---|---|---|
| schema | string | constant |
| rules_sha256 | string | LF sha256 of claim-table-rules.md; equals frozen.json `claim_table_rules.sha256` |
| alpha | number | 0.05 (stats.holm default; the rejected flag only) |
| families | list | one per reason that is the family of at least one contrast entry, sorted by reason id |
| families[].family | string | reason id, e.g. C13-R3 |
| families[].m | int | number of preregistered members (never the number that ran) |
| families[].members | list | entry order; fields below |
| families[].p1_named | list | ids of members counted with p = 1, with their outcome and reason |
| round_level | object | m, members (same fields), threshold 6 |

Member fields: `id`, `weight`, `family`, `moves`, `support_rule`, `threshold`, `outcome` (null when no result file),
`status` (run/not_run/not_estimable), `reason`, `p_raw`, `p_used` (p_raw or 1.0), `run` (bool), `adjusted_p`,
`rule_holds` (bool).

## Claim table (`midigenesis.r6.claim_table.v1`, claim-table.json and claim-table.md)

| Field | Type | Rule |
|---|---|---|
| schema | string | constant |
| rules_sha256 | string | copied from the family table |
| reasons | list | every inventory reason once, inventory order (C01-R1..C20-R4) |
| reasons[].id, claim, before, after | string | after one of `measured: contrary`, `newly backed`, `measured: null`, `measured: not backed after Holm`, `untested` |
| reasons[].entries | list | every entry whose moves list the reason: member fields plus `role` (`family member` or `description or check`) |
| reasons[].p1_named | list | members of the reason's family counted with p = 1 |
| round_level | object | `count`, `threshold` (6), `met` (count >= threshold), `reasons` (ids counted) |
| unknown_reasons | list | reasons named by entries but absent from the inventory, with the entries |

## State

After status is a pure function of the family members' outcomes and adjusted p; no state is kept between runs. Result
files are inputs only.
