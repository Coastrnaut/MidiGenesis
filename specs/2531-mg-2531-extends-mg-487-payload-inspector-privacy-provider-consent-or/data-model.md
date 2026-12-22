# Data model: MG-2531

## ExcludedBarRow

| Field | Type | Rule |
|-------|------|------|
| reason | text | `outside_selection`, `private_track` or `private_region` |
| track | text | the context's track reference; empty for `outside_selection` |
| firstBar | integer | 1-based, >= 1 |
| lastBar | integer | 1-based, inclusive, >= firstBar, <= song bars |

Order: outside_selection by firstBar; private_track by track order in the song; private_region by track order, then firstBar.
Regions of one track (its own and track-0 regions) are clipped to the selection and merged when overlapping or adjacent.

## ExcludedBarListing

| Field | Type | Rule |
|-------|------|------|
| rows | list of ExcludedBarRow | as above |
| text | text | "Not sent: bars A-B, C-D (outside the selection); <ref> (private track, bars E-F); <ref> bars G-H (private)" or "Every bar of the selected tracks in bars X-Y is sent." |

Cross-check refusals: `excluded.range` (outside-selection rows differ from the song bars outside the context range),
`excluded.sent_bar` (a listed bar holds a note of the listed track, or of any track for outside rows), `excluded.row` (a row
out of bounds or with an unknown reason).
