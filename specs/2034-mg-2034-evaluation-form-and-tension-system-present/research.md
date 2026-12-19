# Research: MG-2034

- R1 Restate vs expose: restate the contrast and section-fit rules in a new file; editing metric_song.cpp (read by the
  CHART) is avoided. Equality tests against computeSongDescriptors catch drift. Alternative (exposing internals of
  metric_song.cpp) rejected: it touches a CHART input file.
- R2 Canonical notes: parse with readSmf + smfToComposition; compare per track (in file order) the notes sorted by
  (start, pitch, duration, velocity, channel), plus tempo, meter and key-signature lists. Names, text events and event
  order at one tick are not compared. Alternative: raw event lists (fails on reordering).
- R3 Threshold text: print at the caller's decimals; when rounded value equals rounded threshold but the values differ,
  add decimals one at a time (max 6) until the rounded value differs from the threshold's rounding at that precision.
