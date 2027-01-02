# Quickstart: MG-5376

Prerequisite: a Release build tree (docs/guides, build guide) with `mg_core_tests` and `midigenesis_ws`. The window tests run offscreen (`QT_QPA_PLATFORM=offscreen`).

1. `ctest --preset agent-ninja-release -R "^backlog\.mg_5376\.|^backlog\.mg_3494\.|^cli\.locked_song_user_path$"`: all pass.
2. By hand: `midigenesis_ws studio revision show --revision ID` for a version that Undo wrote in the studio. `note_difference` names the
   notes ([contract](contracts/note-difference.md)); for an edit there is no such field.
3. `midigenesis_ws studio proposals reject ID --dry-run` shows the lists; `studio proposals list` still has the proposal.
