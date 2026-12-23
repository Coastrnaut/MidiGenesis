# Quickstart

Build: `--target mg_qt_tests mg_studio_tests midigenesis_ws` (after a configure).
Run: `ctest --preset agent-ninja-release -R "^backlog\.mg_4145\."`
1. Command line: keep a candidate, write its notes with `candidate export DIR --id ID --out F.json`, change one note in
   scope, `candidate edit DIR --id ID --from F.json` -> child names parent; a file from `export --format json` of the song
   is refused (`candidate.not_from_candidate`);
   parent and song unchanged; a locked-note change and an out-of-scope change are refused, nothing kept.
2. Studio: the tab's Edit as child opens the window on the candidate's track; a note change with the roll's keys and a
   click on Keep as child -> the tab lists the child; the same
   two refusals in the window.
3. The same with a kept candidate that only removes notes, or changes only a controller or a bend: the song's file is
   refused, the candidate's own file is kept and the child still has the change (backlog.mg_4145.fr003_song_file_every_change;
   core.candidate_records).
Planted: keepEdit not called (child never kept), and the store check bypassed; both fail. planted-4145-song-file-accepted
(the song's file accepted) fails fr003_export_then_edit; planted-4145-first-track-active fails
us1_ac1_second_track_keys_and_clicks. planted-4145-removed-notes-return (a candidate that adds nothing is never told apart)
fails fr003_song_file_every_change; planted-4145-child-of-ai-edit-refused (the child checked against the song's
controllers) fails it and core.candidate_records.
