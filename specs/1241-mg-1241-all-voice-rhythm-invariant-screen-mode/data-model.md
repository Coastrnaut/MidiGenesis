# Data Model: All-voice rhythm-invariant screen mode

## ScreenMode
`top` (default) | `all_voice`. Unknown names refused (CLI usage, exit 2).

## ScreenSource (extended)
Adds an optional full reference song (`score`). When absent, all_voice builds a song of one track per given line.

## Representation entry (report `representations[]`, all_voice only)
| Field | Type | Rule |
|---|---|---|
| source | string | source label |
| representation | string | `interval` or `contour` |
| rhythm | string | `sensitive` (interval) or `invariant` (contour) |
| transposition | string | `invariant` |
| n | int | 6 |
| version | string | MG-743 library version `mg-743/1` |
| voices | string | `all` |
| known | bool | false when either set is empty |
| reference_size, shared | int | set sizes |
| containment | number | shared / reference_size, 6 decimals; absent when known is false |
| hit | bool | known and containment >= threshold |

Ordering: sources in input order, then `interval`, `contour`.

## Report additions
- `mode`: always present.
- `representations`, `representation_hits` (sorted names with a hit): all_voice only.
- `outcome` (all_voice): `hit` if the top-line max overlap or any entry hits; else `clear`; `not_screened` with no sources.
