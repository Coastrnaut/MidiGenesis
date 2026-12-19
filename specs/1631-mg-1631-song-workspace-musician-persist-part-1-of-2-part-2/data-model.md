# Data Model: time stop

- **TimeStop** (in FullSongReport, present only after a stop): `message` (string: limit in seconds or ms and that it
  was reached; no part names or bars), `completeSections` (section indices, ascending), `lastCompleteSection` (index or
  none), `remaining` (list of RemainingWindow in plan order).
- **RemainingWindow**: `section` (index), `track` (part name), `fromBar`, `toBar` (1-based inclusive), `stage`
  (foundation | rhythm | orchestration), `key`.
- JSON (`mg.fullsong.report/1`, added only when a stop happened, so reports without a stop are byte-identical):
  `"time_stop": {"message":..., "complete_sections":[...], "last_complete_section": n | null, "remaining":[{"section":..,
  "track":..,"from_bar":..,"to_bar":..,"stage":..,"key":..}]}`.
