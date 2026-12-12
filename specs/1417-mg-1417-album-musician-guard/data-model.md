# Data model: Undeclared cross-track links

## LinkFigure

| Field | Type | Rule |
|---|---|---|
| steps | 4 (interval, timing class) | MG-1234 steps: interval in semitones -12..12, timing class -6..6 |
| tracks | album track ids | songs the figure occurs in, album order, each once |

## AlbumLinks

| Field | Type | Rule |
|---|---|---|
| status | `measured` \| `not_applicable` | not_applicable when MG-1234 measures nothing (fewer than 2 songs with a figure) |
| reason | text | why not applicable; empty when measured |
| figureNotes | 6 | notes per figure (MG-1234) |
| declared | count | declared searchable motifs found in 2 or more songs |
| undeclared | count | MG-1234 link count: different undeclared figures found in 2 or more songs |
| pairs | list of (track id, track id) | unordered pairs sharing at least one listed undeclared figure; earlier song first; album order |
| pairsComplete | bool | false when MG-1234 lists fewer figures (100) than it counts |
| figures | up to 8 LinkFigure | MG-1234 order: most songs first, then by steps |
| notMeasured | track ids | songs without a song version |
| note | text | fixed: "shared figures are measured, not judged; a link may be intended" |

Validation: `scores` must be parallel to the album tracks (else `ws.album.metrics`); a declared motif body that does
not resolve gives `ws.album.bible` (as MG-630).
