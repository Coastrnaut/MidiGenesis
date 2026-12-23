# Research: MG-3923

- Decision: reuse MG-2723's plan marks (src/midi/plan_marks.cpp) rather than add mg:section/mg:motif to song_marks.cpp. Rationale: the
  same mark kinds already exist with a reader on every import; a second writer would duplicate them. Alternative: the 2119 plan's
  song_marks.cpp change (written before MG-2723 was found; rejected).
- Decision: `--song-marks` turns on plan marks in the studio. Rationale: MG-2119's clarification ("only with song marks on"); the studio
  has no `--plan-marks` option and a second opt-in would split one idea. Alternative: a new `--plan-marks` studio option (rejected).
- Decision: the test drives `studio export` in process. Rationale: AC-5 is about the export; the core round trip of the marks is
  already covered by `backlog.r8_450.*` (MG-2723).
