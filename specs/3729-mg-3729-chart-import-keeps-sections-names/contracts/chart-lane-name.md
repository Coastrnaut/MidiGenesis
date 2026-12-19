# Contract: LANE name= (CHART 3) and chart-import report codes (MG-3729)

`LANE <code> channel=<1..16> [program=<0..127>] [name="TEXT"]`, only before the first PAT or SECTION in CHART 3.
`name=` must be the last option; TEXT is 1-200 bytes without `"`. It sets the exported track name of that lane.
Refusals (reader errors on the line): an unterminated or empty quote, a second name, text after the closing quote.

chart-import report (`mg.chart.import/1`, additive): `diagnostics[]` codes `chart.import.marker_moved`,
`chart.import.no_markers`, `chart.import.no_title`; `losses[]` code `chart.import.markers_dropped`.
SONG = track 0's first non-empty name (else "Imported MIDI"). SECTION names = marker texts.
