# Data model: MG-3580

- **Lane** = `Track` of the song: stable ID (`id`, non-zero, unique when usable), display name (any text, may repeat or be empty), role, program, lock flag. Nothing new is stored.
- **Lane reference**: text. Read as a name first; as `id:<n>` (n decimal, no sign, no leading zero) only when no track has that exact name.
- **Lookup result**: the index of one track in stored order, or an error `lane.ambiguous` / `lane.unknown`.
