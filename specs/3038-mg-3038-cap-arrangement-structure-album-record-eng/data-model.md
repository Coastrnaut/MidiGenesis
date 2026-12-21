# Data model: MG-3038

- **AlbumRecord**: album_id, title, revision (number), tracks: id, title, position (1-based), branch id (empty while there is none).
- **AlbumPlace**: kind (branch, version, run), name, album_id as shown there (empty: none shown).
- **AlbumPlacesCheck**: outcome (consistent, different), problems (place and what is wrong).

Rules: the id is the same for every album revision of a workspace. Nothing is stored.
