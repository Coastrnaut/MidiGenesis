# Fresh export fixture

`song.mid` and the three reports were written from one hand-typed note table. No DAW ran: every report says so in
`reaper_version`. They describe what REAPER would report for a correct import, in the format of
`tools/daw/reaper_import_check.lua` (schema 2), so the comparison can be checked without REAPER.

Song: 480 ticks per quarter note, 4/4 for two bars and 3/4 for two bars, 120 BPM and then 100 BPM from bar 3, one marker
"Verse" at bar 3 (tick 3840), end at tick 6720.

| Track | Channel | Program | Notes (start-end pitch/velocity) | Controllers |
|---|---|---|---|---|
| Keys | 1 | 4 | 0-480 60/90, 480-960 64/80, 960-1440 67/85, 1920-2880 72/95, 3840-4320 65/88, 4320-5040 69/70, 5280-6720 60/100 | pedal (64) 127 at 0, 0 at 1920 |
| Bass | 2 | 33 | 0-960 36/100, 960-1920 43/90, 1920-3360 41/92, 3840-5280 36/98, 5280-6240 43/84 | none |

The test `daw.reaper_schema2_exact` exports `song.mid` with `midigenesis midi-export`, prepares the run with
`cmake/owner/reaper_import.cmake` and compares the new files with `reports/`.
