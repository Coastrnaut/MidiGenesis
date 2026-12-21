# Research: MG-2135

- **D1 Placement**: composer module (owns SongBrief); not the song flow, whose draft-branch base change is a follow-up
  (spec Clarifications). Alternative: change `studio song create` now (rejected: changes recorded flows and captures).
- **D2 Bars**: ceil(durationSeconds x tempo / 60 / meter numerator x (4 / denominator)) beats-per-bar in quarter units:
  beats per bar = numerator x 4 / denominator quarter notes; at least 1. 20 s, 96 qpm, 3/4: 32 quarters / 3 = 11 bars.
- **D3 Hash**: sha256Hex(toJson(composition).dump()), the serialization every project hash already uses.
- **D4 Recorded hash**: written once into the fixture from the first run on Windows and checked on every platform
  (pure integer and string data; the tempo is stored as integer microseconds).
