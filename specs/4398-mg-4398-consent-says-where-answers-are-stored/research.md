# Research: The consent says where answers are stored (MG-4398)

## 1. Where the answers are (read on 2026-12-23, base e16ba99584)

| Studio way | Folder given to the route | Answer file |
|---|---|---|
| Tab **AI verbs** (`src/gui/ai_verb_panel.cpp:603`) | none, so the route's own | `<data folder>/claude-cli/projects/<song id>/provider/claude-cli/replies/call-N.txt` |
| New song with AI (`src/gui/brief_editor.cpp:669`) | none, so the route's own | the same |

- The data folder comes from `src/gui/ai_connection_wiring.cpp:155-190`: the application data folder, or the folder of the settings file when one is
  given. The folder of the song is never used.
- **Corrected on 2026-12-23**: the first reading missed that the song keeps the chart of an answer, word for word, as `mgchart.source`
  (`src/workspace/chart_project.cpp:123`). It gets there when the person applies a new song (`src/gui/ai_verb_panel.cpp:767`,
  `src/gui/ai_new_song_window.cpp:136`), and without Apply in the draft of **Write** (`src/orchestration/sentence_song.cpp:261`). When the answer has
  no BEGIN CHART and END CHART lines but is a whole song, the whole answer is taken (`src/ai/verb_reply.cpp:568-580`). The words around the chart are
  not stored in the song. A changed section is stored as a candidate before **Apply** (`src/gui/ai_verb_panel.cpp:714`); discarding it only adds an
  entry (`src/orchestration/candidates/candidate_flow.cpp:544`).
- **Decision**: "in its own data folder on this computer", and a second sentence about the parts that the song can contain.
- **Alternatives considered**: "in the song's folder", as the ledger row says: untrue on both ways. "not in the song's folder" (the version of
  09:41): true of the file, but the chart is in the song. Moving the files into the song's folder: a change of
  what is stored and of what an archive holds; not asked for.

## 2. What happens when the song goes

- The studio removes a song from the library (`src/gui/panels.cpp:1479-1486`, the entry in the library's index only). It has no command that deletes
  the song's folder.
- Neither case touches the data folder.
- **Decision**: "it stays there when you delete the song" (the owner's wording). It is true in both cases, so a reader may take it for either.
- **Alternatives considered**: naming both cases in the consent: longer; the guide names them.

## 3. Song batches

- A batch does not use this consent. It keeps its answers in its run folder and has its own approval (MG-4397). The sentence says "each answer" of
  the sends that this text describes.
