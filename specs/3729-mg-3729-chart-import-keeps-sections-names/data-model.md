# Data model: MG-3729

- **LaneMidi** (CHART 3 LANE line): channel, program, `name` (optional, 1-200 bytes, no `"` or line break).
- **Section start**: bar index, name (marker text, "Part 1" for leading bars, "Name k" for splits).
- **Report additions**: diagnostics `chart.import.marker_moved`, `chart.import.no_markers`, `chart.import.no_title`;
  loss `chart.import.markers_dropped`; `track_names_dropped` and `text_dropped` now exclude kept names and markers.
