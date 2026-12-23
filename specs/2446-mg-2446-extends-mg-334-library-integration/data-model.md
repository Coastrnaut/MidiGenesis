# Data Model: MG-2446

| Entity | Fields | Rules |
|---|---|---|
| SongFolderCheck | `kind` (song, inside_song, importable, not_song, missing, not_folder); `code`; `sentence`; `songFolder` (name, inside_song only); `importable` (count) | code empty for song; sentence names folders by last name only |
| LibraryEntry (MG-334) | id, path, state, lastOpened, ... | one per identity; a song pick sets path, state ok, lastOpened now |

Reason codes: `ws.library.inside_song`, `ws.library.importable`, `ws.library.not_song`, `ws.library.folder_missing`,
`ws.library.not_folder`.
