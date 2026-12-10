# Data model: recipes (MG-1068)

## Recipe (`mg.recipe/1`)
| Member | Type | Rule (finding code) |
|--------|------|---------------------|
| schema | string | exactly `mg.recipe/1` (`recipe.bad_json`) |
| id | string | `[a-z][a-z0-9_]{2,47}` (`recipe.bad_id`) |
| version | integer | 1..999 (`recipe.bad_version`) |
| name | string | 1..80 printable ASCII (`recipe.bad_text`) |
| use_case | string | 1..160 printable ASCII (`recipe.bad_text`) |
| description | string | 1..512 printable ASCII (`recipe.bad_text`) |
| preset | string | catalogued genre preset (`recipe.unknown_preset`) |
| tempo | object {min,max,default} | 40 <= min <= default <= max <= 200 (`recipe.tempo_range`) |
| key | object {tonic,scale} | tonic integer 0..11, scale known to theory (`recipe.bad_key`) |
| meter | string `N/D` | N 1..32, D in {1,2,4,8,16,32} (`recipe.bad_meter`) |
| form | string | form template id, inline `label:bars,...`, or non-historical arrangement template (`recipe.bad_form`) |
| roles | array of RecipeRole | 1..12 entries (`recipe.no_roles`), each role once (`recipe.duplicate_role`) |

## RecipeRole
| Member | Type | Rule |
|--------|------|------|
| role | string | a track role name (`recipe.unknown_role`) |
| strategy | string | registered (`recipe.unknown_strategy`), enabled (`recipe.disabled_strategy`), declares the role (`recipe.role_pairing`) |
| instrument | string, optional | known instrument (`recipe.unknown_instrument`); empty/absent = role default |
| range | object {low,high}, required for pitched roles, absent for drums/percussion | 0 <= low, high <= 127, high - low >= 12, inside instrument range and the role's lane (`recipe.range`) |
| min_energy | number | 0..1 (`recipe.bad_param`), and at most the highest section energy (`recipe.silent_role`) |
| params | object name -> number, optional | declared by the strategy, in range, integer when integer (`recipe.bad_param`) |


Field paths: `id`, `tempo`, `roles[2].strategy`, `roles[0].params.density` etc. Findings are ordered by the member
order above, then by role index, then by member order inside the role.

## RecipeMigration
`from` (old id, not a current recipe id), `to` (an existing recipe id), `reason` (non-empty). Built-in table: empty.

## RecipeCatalog
Ordered recipes (unique ids) and migrations; `make` refuses duplicates and bad migrations (`recipe.bad_migration`).
`resolve(id)`: exact id -> recipe; migration source -> target + migration; else `recipe.unknown`.

## Compose manifest (`mg.recipe.compose/1`)
`schema, recipe {id, version}, migration (null or {from,to,reason}), seed, tempo, key {tonic, scale}, meter, form,
sections [{label, start_bar, bars}], roles [{role, track, strategy, instrument, range (null or {low,high}),
lowest, highest, notes, range_moves}], fallbacks [text], midi {bytes, sha256}` (sha256 filled by the caller from the
written bytes).
