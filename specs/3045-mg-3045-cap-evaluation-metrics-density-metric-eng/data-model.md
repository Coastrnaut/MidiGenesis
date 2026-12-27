# Data model: MG-3045

songBars = song.totalBars(); songEnd = barToTick(songBars); songBeats = songEnd / ppq.
Span of a note: [start, min(start + duration, cut end)); kept for time only when its length > 0.
union(spans) = total length of the merged spans (sort by start, merge overlapping or touching).

PartDensity {part, role, notes, notesPerBar, soundingBeats, soundingShare}
- notes = notes with start < songEnd (length 0 included)
- notesPerBar = notes / songBars (0 when songBars = 0)
- soundingBeats = union(spans cut to [0, songEnd)) / ppq; soundingShare = soundingBeats / songBeats (0 when songBeats = 0)

SectionDensity {section (label), startBar, bars, notes, notesPerBar, soundingBeats, soundingShare}, sections in stored order
- range [barToTick(startBar), barToTick(startBar + bars)), cut at songEnd
- notes = notes of every part with start in the range; notesPerBar = notes / bars
- soundingBeats = union of every part's spans cut to the range / ppq; share = / range beats

DensityReport {schema "mg.density_report/1", about, songBars, songBeats, parts, sections}; empty() when the song has no parts.
Rounding: every double rounded to 4 decimals in the JSON.
