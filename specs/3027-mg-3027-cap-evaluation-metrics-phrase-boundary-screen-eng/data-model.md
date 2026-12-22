# Data model: MG-3027

PhraseRow: `index` (1..), `start`, `end` (ticks; shown as "bar:beat" via the time map), `quarters` (double, (end - start) / ppq, end = latest note end), `rest_before` (double quarters, absent for the first), `notes` (int).

PhraseBoundaryRow: `section` (label or "window N"), `bar` (1-based boundary bar), `kind` (PAC|IAC|HC|PC|DC|none|unknown), `label` (closing|open|unknown), `reason` (MG-1985 reason or ""), `cadence` (bool: kind in PAC, IAC, HC, PC, DC), `join` (rest|no_rest|song_end|none; none only without a melody), `phrase` (index of the rest-split phrase holding the boundary when join = no_rest).

PhraseBoundaryReport: `source` (lead|theme|fallback|none), `phrases`, `boundaries`, `note` ("no melody" when phrases is empty). Always shown in normal analyze output.
