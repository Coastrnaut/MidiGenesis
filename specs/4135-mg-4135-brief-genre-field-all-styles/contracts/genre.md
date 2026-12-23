# Contract: the genre of a brief

1. Accepted: any id of the style list (`genreProfileIds()`), ignoring letter case.
2. Refused: anything else, with the issue `'<genre>' is not a known genre profile; known: <id>, <id>, ...` (every id, in list order).
3. The studio's brief list shows "Not set" and then every style of the list by its name, with its id as the value.
4. `midigenesis generate --preset <id>` with a brief option sets the brief's genre to `<id>` for every id of the list.
5. The song flow's `genre.available` is the list.
