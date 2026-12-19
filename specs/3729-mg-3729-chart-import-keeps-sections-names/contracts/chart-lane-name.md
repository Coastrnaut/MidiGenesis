# Contract: LANE name= (CHART 3) and chart-import report codes (MG-3729)

`LANE <code> channel=<1..16> [program=<0..127>] [name="TEXT"]`, only before the first PAT or SECTION in CHART 3.
`name=` must be the last option; TEXT is 1-200 bytes without `"`. It sets the exported track name of that lane.
Refusals (reader errors on the line): an unterminated or empty quote, a second name, text after the closing quote.

chart-import report (`mg.chart.import/1`, additive): `diagnostics[]` codes `chart.import.marker_moved`,
`chart.import.notes_cross_section`, `chart.import.no_markers`, `chart.import.no_title`; `losses[]` code
`chart.import.markers_merged`. SECTION start bars equal the marker bars (off-grid markers snapped and reported).

TAKE in a chart with MAP lines: a note may ring past its section's end; no note may end more than 4 x PPQ ticks after
the song end ("TAKE exceeds section"). Charts without MAP lines keep the per-section rule.
SONG = track 0's first non-empty name (else "Imported MIDI"). SECTION names = marker texts.
