# Data model: MG-2269

- SongBrief.progression: list of roman numerals, 0..64 items, each 1..16 bytes; absent = not stated; written only when
  non-empty.
- Progression finding (diagnostic): code `mgl.sem.brief_progression_bar`, severity note, path `/progression/<i>`, message
  names bar, asked chord (symbol and roman) and plan chord.
- Triad class: major | minor | diminished | augmented | suspended | power (power matches major and minor).
