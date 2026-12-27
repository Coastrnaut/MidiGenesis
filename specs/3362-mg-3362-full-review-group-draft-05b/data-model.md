# Data Model: MG-3362

- **ControlEntry**: id, apply (setting -> request change), target (`mean_velocity`), sign (+1 or -1), offTarget (key, tempo,
  metre, section_count).
- **SweepDesign**: settings (5 values 0..1), seeds (8), presets (3), shuffle (check program only).
- **Cell**: preset, seed, per setting {target, notes_per_bar, key, tempo, metre, section_count} or `unavailable`, and rho
  (number or null).
- **ControlResult**: id, cells, defined_cells, median_rho (number or null), verdict (responsive, weak, inert, off_target,
  undetermined), moved: a list of {field, preset, seed, settings}.
- **SweepReport**: schema `mg.lab.sweep/1`, design, controls (ControlResult list), pass (bool).

Verdict precedence: off_target > inert > undetermined > responsive > weak. `pass` is true only when every control is
responsive.
