# Data model: Undeclared cross-track links

## LinkFigure

| Field | Type | Rule |
|---|---|---|
| intervals | 5 integers | the figure's pitch intervals in semitones |
| tracks | album track ids | songs the figure occurs in, album order, each once |

## AlbumLinks

| Field | Type | Rule |
|---|---|---|
| status | `measured` \| `not_applicable` | not_applicable when fewer than 2 songs have a song version |
| reason | text | why not applicable; empty when measured |
| figureNotes | 6 | notes per figure |
| declared | count | declared searchable motifs found in 2 or more songs |
| undeclared | count | distinct undeclared figures found in 2 or more songs |
| pairs | list of (track id, track id) | unordered pairs sharing at least one undeclared figure; earlier song first; album order |
| figures | up to 8 LinkFigure | undeclared links, most songs first, then intervals ascending |
| notMeasured | track ids | songs without a song version |
| note | text | fixed: "shared figures are measured, not judged; a link may be intended" |

Validation: `scores` must be parallel to the album tracks (else `ws.album.metrics`); a declared motif body that does
not resolve gives `ws.album.bible` (as MG-630).
