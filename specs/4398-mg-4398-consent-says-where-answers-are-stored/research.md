# Research: The consent says where answers are stored (MG-4398)

## 1. Where the answers are (read on 2026-12-23, base e16ba99584)

| Studio way | Folder given to the route | Answer file |
|---|---|---|
| Tab **AI verbs** (`src/gui/ai_verb_panel.cpp:603`) | none, so the route's own | `<data folder>/claude-cli/projects/<song id>/provider/claude-cli/replies/call-N.txt` |
| New song with AI (`src/gui/brief_editor.cpp:669`) | none, so the route's own | the same |

- The data folder comes from `src/gui/ai_connection_wiring.cpp:155-190`: the application data folder, or the folder of the settings file when one is
  given. The folder of the song is never used.
- A new song keeps the fingerprint and the size of the answer, not its text (`src/gui/sentence_song.cpp:88`). The music that was accepted is of
  course in the song.
- **Decision**: "in its own data folder on this computer, not in the song's folder".
- **Alternatives considered**: "in the song's folder", as the ledger row says: untrue on both ways. Moving the files into the song's folder: a change of
  what is stored and of what an archive holds; not asked for.

## 2. What happens when the song goes

- The studio removes a song from the library (`src/gui/panels.cpp:1479-1486`, the entry in the library's index only). It has no command that deletes
  the song's folder.
- Neither case touches the data folder.
- **Decision**: "it stays there when you remove the song from the library or delete the song's folder".
- **Alternatives considered**: "it stays there when you delete the song": the studio has no such command, so the reader could take it for either.

## 3. Song batches

- A batch does not use this consent. It keeps its answers in its run folder and has its own approval (MG-4397). The sentence says "each answer" of
  the sends that this text describes.
