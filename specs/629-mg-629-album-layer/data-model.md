# Data model: Album layer (MG-629)

## Album (`mg.album/1`, canonical JSON = sorted keys, no whitespace)

| field | type | rule |
|---|---|---|
| schema | string | exactly `mg.album/1` |
| title | string | 1..128 bytes UTF-8, no control characters |
| concept | string | 0..2000 bytes, no control characters except newline |
| bible | object | see Bible |
| arc_template | string | `classic-v1` |
| margin | number | 0..0.25 (default 0.05) |
| tracks | array | 0..16 Track, ids unique (an album may start empty) |

Unknown fields anywhere: refused (`ws.album.field`). Canonical bytes <= 12288.

## Bible

| field | type | rule |
|---|---|---|
| motifs | array | 0..8 of {name: `[A-Z][A-Z0-9_]{0,31}` unique, mgl: 1..400 printable ASCII, parses as an MGL THEME body} |
| harmonic_signature | string | 0..64 bytes; when present, `-`-separated roman numerals (MGL roman numeral rule) |
| palette | array | 0..16 of {part: `[a-z0-9_-]{1,32}` unique, program: 0..127} |
| tempo_band | object | {min, max} integers 20..300, min <= max |
| keys | array | 1..6 album keys, unique |

Album key: `<tonic> <mode>`; tonic A-G with optional `#` or `b`; mode in major, minor, ionian, dorian, phrygian,
lydian, mixolydian, aeolian, locrian.

## Track

| field | type | rule |
|---|---|---|
| id | string | `[a-z0-9][a-z0-9-]{0,31}`, unique |
| title | string | 1..128 bytes |
| key | string | album key |
| tempo | integer | 20..300 |
| energy | number | 0..1 (planned) |
| slot | string | opener, up, down, closer, unassigned |
| branch | string? | `brn_` id of a branch of the same workspace; must exist when committed |

Track order in `tracks` is the album order.

## Album revision (event `album.committed`, subject = workspace id)

`{schema:"mg.album.revision/1", number:n>=1, base:"a<n-1>-<hash>"|null, hash:<sha256 of canonical album>,
author:<actor label>, reason:<=2000 bytes, album:{...}}`. Token: `a<number>-<hash>`. Append-only; head = highest
number. State transitions: none -> rev 1 (base null) -> rev n+1 (base = token of rev n).

## Track readings

trackId, source (`measured` | `planned`), planEnergy?, notesPerSecond?, meanVelocity?, energy (combined), tempo,
key, form (section types joined by `-`), seconds, notes.

## Arc report

template, margin, order (track ids), readings, rules[{id, outcome pass|fail|not_applicable, detail}], violations
(order-dependent failures; alternation counts each failing step), findings (album-level failures), keyFlow, pass.

## Export manifest (`mg.album.export/1`)

album (canonical object), revision token, tracks[{position, id, title, slot, branch, revision, mid, mgl, mid_sha256,
mgl_sha256, readings}], arc report.
