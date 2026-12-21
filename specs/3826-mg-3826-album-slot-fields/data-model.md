# Data model: album slot fields

Optional fields of an entry in `tracks` of `mg.album/1`. Each is written only when stated, after `slot` rules of the album:

| JSON field | Type | Rule |
|---|---|---|
| `brightness` | text | `dark`, `middle` or `bright` |
| `metre` | text | `N/D`, N 1 to 64 without leading zero, D one of 1, 2, 4, 8, 16, 32, 64 |
| `form_template` | text | id of a form template (not an alias) |
| `bars` | whole number | 1 to 2048 |
| `motif` | text | name of a motif in the album's bible |
| `transform` | text | `prime`, `transposition`, `inversion`, `retrograde`, `retrograde_inversion` or `scaled`; needs `motif` |

A broken rule gives the error `ws.album.slot_field`, naming the track and the field. A wrong JSON type gives `ws.album.field`.

Slot report (`slot_fields` in the answer of `studio album check`):

- `outcome`: `fail` when a field fails, else `not_measured` when a field is not measured, else `pass`.
- `tracks[]`: only tracks that state a field. `id`, `fields[]`: `field`, `outcome` (`pass`, `fail`, `not_measured`), `wanted`, `found`
  (both text; `found` empty when not measured), `reason` (empty unless not measured).
- `note`: compares the plan with the song, no judgement of quality.
