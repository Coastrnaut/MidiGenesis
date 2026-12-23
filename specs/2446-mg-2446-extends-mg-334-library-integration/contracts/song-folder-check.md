# Contract: song folder check and `library opened` (MG-2446)

`SongFolderCheck mg::ws::checkSongFolder(const std::string& path, std::string_view markerFile)` (Qt-free, read-only):

| kind | code | sentence (NAME = last folder name) |
|---|---|---|
| song | (empty) | (empty) |
| inside_song | ws.library.inside_song | "The folder NAME is inside the song folder SONG; open SONG instead." |
| importable | ws.library.importable | "The folder NAME is not a song, but it holds N files that may be imported; use Import to make a song from them." |
| not_song | ws.library.not_song | "The folder NAME is not a song folder." |
| missing | ws.library.folder_missing | "The folder NAME does not exist." |
| not_folder | ws.library.not_folder | "NAME is a file, not a folder; pick the song's folder (or use Import for a file)." |

`midigenesis_ws library opened FOLDER --index FILE [--json]`:
- song: unchanged from MG-334 (records the opening; a moved identity's entry is updated in place); exit 0.
- missing: exit 3; other wrong kinds: exit 7; the error object carries the code and sentence; the library file is not
  written.
