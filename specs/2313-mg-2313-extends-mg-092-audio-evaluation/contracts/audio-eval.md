# Contract: MG-2313

- `trackRenderReport(song, opt) -> Result<std::vector<TrackRenderLine>>`, song track order.
- `trackRenderReportText(lines) -> std::vector<std::string>`: "<name>: <status> (peak <p> dBFS, RMS <r> dBFS[, <n> clipped
  samples])" per track (one decimal), then "silent: <names|none>; clipped: <names|none>".
- `matchLoudnessAB(a, labelA, b, labelB) -> Result<LabelledAB>`; text line 1 "labelled comparison, not blind; equal
  loudness is not a quality judgement", then "<label>: gain <g> dB, RMS <before> -> <after> dBFS" per side.

Muted tracks are not rendered: their line is `<name>: muted` with no measurements, and they appear in neither summary list.
