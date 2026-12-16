# Data Model: Recipe descriptions state how they differ from their base preset

## PresetDifference (new, value)
| Field | Type | Meaning |
|---|---|---|
| kind | string | `role_added`, `role_dropped`, `role_changed`, `tempo_range` |
| tokens | list of strings | words that name it: role name and strategy id (roles), "<min>-<max> BPM" (tempo) |

## RecipeFinding (existing)
New codes: `recipe.description_copies_preset`, `recipe.description_no_difference`; field `description` (single
recipe) or `recipes[<id>].description` (catalogue).
