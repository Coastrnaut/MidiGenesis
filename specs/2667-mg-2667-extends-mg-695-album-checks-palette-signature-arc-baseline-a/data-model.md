# Data model: MG-2667

## TrackTimbre
| field | type | rule |
|---|---|---|
| track | string | album track id |
| measured | bool | false when no song version |
| parts | int | pitched parts with notes |
| programs | int[] | sorted unique programs of those parts |
| exact | number or null | in-palette parts / parts; null when parts = 0 or not measured |
| family | number or null | parts whose program / 8 is a palette family / parts; null as above |
| distance | number or null | 1 - exact |

## AlbumTimbre
| field | type | rule |
|---|---|---|
| status | string | `measured` / `not_measured` / `not_applicable` |
| reason | string | empty when measured |
| palette_programs | int[] | sorted unique |
| palette_families | int[] | sorted unique program / 8 |
| tracks | TrackTimbre[] | album order |
| measured | int | tracks with parts > 0 |
| mean_exact, mean_family, min_exact, max_exact | number or null | over measured tracks; null when none |
| not_measured | string[] | tracks without a song version |
| statement | string | "a descriptor of the declared palette, not a quality judgement" |
