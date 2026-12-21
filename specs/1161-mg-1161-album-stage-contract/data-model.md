# Data model: MG-1161

- **Record**: `schema`, `album_revision`, `binary_sha256`, `bible`, `not_declared`, `songs`, `seams`,
  `seam_tempo_rule`, `sha256`.
- **Song receipt**: `id`, `position` (from 1), `bible_sha256`, `declared` {`tempo`, `key`}, `realised`: `missing`, or
  {`tempo_start`, `tempo_end`, `keys`, `programs`, `motifs`}. Programs: sorted, pitched parts only.
- **Seam**: `from`, `to`, `tempo` {`end`, `start`, `outcome`: `within_band`, `outside_band` or `missing`}, `key`: the
  declared relation name or `undeclared`.
- **Not declared**: the names of the empty bible parts (motifs, palette, harmonic signature).
