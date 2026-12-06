# Data model: MG-703 (`mg.album.motif_map/1`)

| Entity | Fields |
|---|---|
| map | schema, seed, draws, band, song_chance, motifs[], songs[] (id, measured) |
| motif | name, notes, status (`searched` \| `not_searchable`), coverage, cells[] |
| coverage | songs_searched, songs_with_use, observed (ratio), expected_count, band_upper_count, band_upper (ratio), verdict (`above_chance` \| `within_chance`) or reason |
| cell (song x motif) | song, status (`searched` \| `not_measured`), whole_uses, fragments, by_form{prime,inverted,retrograde}, by_type{...}, chance_rate (null when no interval pool), chance_mean, found, found_above_chance, occurrences[] |
| occurrence | track, voice, section (optional), bar, beat, bar_last, form, type, semitones, start_tick, end_tick |

Validation: `songs_with_use <= songs_searched`; `band_upper_count <= songs_searched`; occurrences ordered by start
tick, track, voice order, form.
