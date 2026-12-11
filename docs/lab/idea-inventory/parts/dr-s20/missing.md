# dr-s20 missing and partly-done ideas

Source: docs/lab/paper/search-log.jsonl at f91f77541 (read in full, 1398 lines).

## Recover

- R-IDEA-42009 (partly done): power-cut test of the workspace store. MG-351 covers process kills and simulated
  write failures only, and its acceptance keeps hardware power-cut evidence separate.

## Export

- R-IDEA-42013 (missing): MusicXML import or a test reader. Without one, MusicXML export loss cannot be measured
  (MG-774 dropped its MusicXML secondary).
- R-IDEA-42035 (missing): a tool that writes the paper's artifact manifest and reports how many outputs a recorded
  command can regenerate. Today the manifest is hand-written and one command was pending.

## Hear (metrics)

- R-IDEA-42023 (partly done): genre bands are calibrated on engine output. Label each band's calibration source, and
  calibrate on admissible reference music where rights allow.
- R-IDEA-42024 (partly done): a metric of how often each planned motif is realised, by development type. The current
  metrics count generic interval patterns or theme presence only.
- R-IDEA-42025 (partly done): chord_tone_ratio mixes all pitched tracks. Add a per-role value so a wrong-note melody
  is not hidden by a correct bass.
