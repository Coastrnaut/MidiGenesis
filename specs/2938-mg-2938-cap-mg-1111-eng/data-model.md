# Data model: MG-2938

- **Draft review** (per token T): `token` (result.album.token), `order` (result.order), `tracks[]` {id, branch (branch id, string or null), song_revision (string or null)}, `pairs[]` {a, b}.
- **Expected pairs**: list "a|b" for positions i < j of the measured tracks in `order`.
- **Main head**: `head` of the `branches[]` row named "main" in `info --json`.
