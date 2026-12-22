# Data model: MG-2531

## ExcludedBarRow

| Field | Type | Rule |
|-------|------|------|
| reason | text | `outside_selection`, `private_track`, `private_region` or `note_limit` |
| track | text | the context's track reference; empty for `outside_selection` and `note_limit` |
| firstBar | integer | 1-based, >= 1 |
| lastBar | integer | 1-based, inclusive, >= firstBar, <= song bars |

Order: outside_selection by firstBar; private_track by track order in the song; private_region by track order, then firstBar;
then note_limit (only for a context cut at its note limit: from the bar of the first cut note to the selection's end).
Regions of one track (its own and track-0 regions) are clipped to the selection and merged when overlapping or adjacent.

## ExcludedBarListing

| Field | Type | Rule |
|-------|------|------|
| rows | list of ExcludedBarRow | as above |
| notesSent, notesTotal | integer | notes the context carries and the notes there were (notesTotal -1: more than 20000); set for a cut context |
| text | text | "Notes not sent: bars A-B, C-D (outside the selection); <ref> (private track, bars E-F); <ref> bars G-H (private); from bar N, notes over the limit of L (S of T notes sent)" or "The notes of every bar of the selected tracks in bars X-Y are sent." |

Cross-check refusals: `excluded.range` (outside-selection rows differ from the song bars outside the context range),
`excluded.sent_bar` (a listed bar holds a note of the listed track, or of any track for outside rows), `excluded.row` (a row
out of bounds or with an unknown reason), `excluded.truncated` (a cut context without a note_limit row, a note_limit row for a
context that was not cut, or a sent note after the note_limit row's first bar).
