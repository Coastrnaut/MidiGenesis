# Data Model: MG-3362

- **SweepControl**: id, apply (setting -> request change), sign (+1 or -1). The target is notes per bar for all; the off-target
  fields are the same four for all: key, metre, sections, tempo.
- **SweepDesign**: settings (0..1, evenly spread), seeds, presets.
- **SweepSong**: notesPerBar (0 without notes), partVelocity (part, mean velocity; parts with notes only), and tempo, metre, key,
  sections, each written out over the whole song.
- **SweepCell**: preset, seed, a song or none per setting, failure (the first reason), available (a song at every setting), rho (0
  when the target is the same at every setting, null when unavailable), loudness per setting (null when no part has notes at every
  setting).
- **PresetVerdict**: preset, verdict, cells, available, medianRho (null without an available cell).
- **ControlVerdict**: id, verdict, namedPresets (the presets that have it; empty when responsive), presets, cells, moved: a list of
  {field, preset, seed, settings}, where settings differ from the first song of the cell.
- **SweepReport**: schema `mg.lab.sweep/1`, design, controls, not_swept (`creativity`: "not swept: it acts as steps"), pass, text.

Order: off_target > undetermined > inert > reversed > weak > responsive. `pass` is true only when every control is responsive.
