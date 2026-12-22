# Data model: MG-2938

- **Draft review** (per token T): `token` (result.album.token), `order` (result.order), `tracks[]` {id, branch, song_revision}, `pairs[]` {a, b}.
- **Expected pairs**: list "a|b" for positions i < j of the measured tracks in `order`.
- **Main head**: head revision of the main branch from `info`.
