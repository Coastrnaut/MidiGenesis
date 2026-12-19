# Data Model: MG-2035

- **SectionCadence** (existing, mg.section_cadence/1): the local reading uses the same row; `keySource` gains the value
  `local_estimate`. Windows use labels `window N` (1-based), firstBar/lastBar 0-based inclusive.
- **CpPair** (existing): for a three-voice track T the ids are `T:upper/T:middle`, `T:middle/T:lower`,
  `T:upper/T:lower`; `split` is true.
- **CpFinding** (existing): `pair` carries the pair id, so the finding names the two voices.
