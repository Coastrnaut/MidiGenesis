# Data model: MG-3729

- **LaneMidi** (CHART 3 LANE line): channel, program, `name` (optional, 1-200 bytes, no `"` or line break).
- **Section start**: bar index, name (marker text, "Part 1" for leading bars, "Name k" for splits).
- **Report additions**: diagnostics `chart.import.marker_moved` (per moved marker), `chart.import.notes_cross_section`
  (per note sounding across a section start), `chart.import.no_markers`, `chart.import.no_title`; loss
  `chart.import.markers_merged` (per marker sharing a bar line with an earlier one; `markers_dropped` is no longer
  emitted); `track_names_dropped` and `text_dropped` now exclude kept names and markers.
