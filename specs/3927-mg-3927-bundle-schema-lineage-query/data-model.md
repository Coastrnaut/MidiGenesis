# Data Model: MG-3927

`lineage_query` (result of `mg_evidence lineage query ID`):

| Field | Type | Required |
|---|---|---|
| id | string | yes |
| complete | boolean | yes |
| missing | string or null | yes |
| chain | array of objects | yes |

No other field is allowed. The five other shapes are unchanged.
