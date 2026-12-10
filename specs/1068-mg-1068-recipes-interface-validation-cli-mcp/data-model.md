# Data model: recipes (MG-1068)

## Recipe (`mg.recipe/1`)
| Member | Type | Rule (finding code) |
|--------|------|---------------------|
| schema | string | exactly `mg.recipe/1` (`recipe.bad_json`) |
| id | string | `[a-z][a-z0-9_]{2,47}` (`recipe.bad_id`) |
| version | integer | 1..999 (`recipe.bad_version`) |
| name | string | 1..80 printable ASCII (bytes 0x20..0x7E) (`recipe.bad_text`) |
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
| range | object {low,high}, required for pitched roles, absent for drums/percussion | 0 <= low, high <= 127, high - low >= 12, inside the instrument range and inside the role's default arrangement lane (song engine lane table: bass 28-55, piano 48-84, lead 67-91, pad 48-72, strings 55-84, arpeggio 60-88, guitar 45-76, winds 60-91, brass 48-79, chords 48-76, other 48-84); a pitched role with no lane is bounded by its instrument only (`recipe.range`) |
| min_energy | number | 0..1 (`recipe.bad_param`), and at most the highest section energy (`recipe.silent_role`) |
| params | object name -> number, optional | declared by the strategy, in range, integer when integer (`recipe.bad_param`) |


Field paths: `id`, `tempo`, `roles[2].strategy`, `roles[0].params.density` etc. Findings are ordered by the member
order above, then by role index, then by member order inside the role, and parameters by name (byte order).

## RecipeMigration
`from` (old id, not a current recipe id), `to` (an existing recipe id), `reason` (non-empty). Built-in table: empty.

## RecipeCatalog
Ordered recipes (unique ids) and migrations; `make` refuses duplicates and bad migrations (`recipe.bad_migration`).
`resolve(id)`: exact id -> recipe; migration source -> target + migration; else `recipe.unknown`.

## Compose manifest (`mg.recipe.compose/1`)
`schema, generator (build version), recipe {id, version}, migration (null or {from,to,reason}), seed, tempo, key {tonic, scale}, meter, form,
sections [{label, start_bar, bars}], roles [{role, track, strategy, instrument, range (null or {low,high}),
lowest, highest, notes, range_moves}], fallbacks [text], midi {bytes, sha256}` (sha256 filled by the caller from the
written bytes).

## Built-in recipes (version 1, catalog order)

Ranges are inside instrument range and lane. Form energies follow the song engine's section types (intro .3, verse .5,
chorus .8, solo .85, outro .25, others .5). No listening or quality claim.

| id | preset | tempo min/default/max | key | form (bars) | roles: role strategy instrument range min_energy |
|----|--------|----------------------|-----|-------------|--------------------------------------------------|
| pop_first_sketch | pop | 100/112/120 | C major (0) | intro:4,verse:8,chorus:8,outro:4 (24) | drums drums_rock - - .3; bass bass_root_fifth electric_bass 31-55 0; piano comp_broken acoustic_piano 48-79 0; pad pad_voice_led synth_pad 50-72 .45; lead motif_repetition synth_lead 67-88 0 |
| rock_first_sketch | rock | 110/120/130 | E major (4) | intro:4,verse:8,chorus:8,solo:8 (28) | drums drums_rock - - 0; bass bass_octave electric_bass 31-55 0; guitar ii_guitar_voicing clean_guitar 45-76 0; lead call_response clean_guitar 67-86 .3 |
| lofi_first_sketch | lofi_hiphop | 70/74/84 | F major (5) | intro:4,loop1:8,break:4,loop2:8,outro:4 (28) | drums drums_breakbeat - - .3; bass bass_root_fifth electric_bass 31-55 0; piano comp_comping electric_piano 48-79 0; lead contour_descending clean_guitar 67-86 .5 |
| rnb_first_sketch | rnb | 70/80/90 | E-flat major (3) | intro:4,verse:8,chorus:8,outro:4 (24) | drums drums_broken_beat - - 0; bass bi_syncopated_anticipation electric_bass 31-55 0; piano gv_ghost_variation electric_piano 48-79 0; pad pad_voice_led strings 55-72 .45; lead ornamented_phrase synth_lead 67-88 0 |
| trap_first_sketch | trap | 130/140/150 | C-sharp minor (1) | intro:4,hook1:8,verse:8,hook2:8 (28) | drums drums_half_time - - 0; percussion rg_hemiola - - .3; bass bass_pedal synth_bass 30-55 0; chords comp_ostinato electric_piano 48-76 0; lead contour_inverted_arch synth_lead 67-88 .4 |

Meter 4/4 for all. Migration table: empty.
- Implement note (2026-12-10): three table cells changed after the built-in catalog was validated against the strategy registry's role pairing (FR-005): rock guitar uses ii_guitar_voicing (comp_ostinato serves piano/chords only), lofi bass uses bass_root_fifth (gv_laid_back_bass serves lead/piano), rnb's pad_voice_led part plays on role pad with the strings instrument, range 55-72 (pad_voice_led serves pad only).
