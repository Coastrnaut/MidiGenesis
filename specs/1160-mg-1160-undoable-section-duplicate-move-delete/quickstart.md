# Quickstart

Compile `section_edit_check`, `section_ops_undo_check` and `test_section_edit_panel`. The runs belong to the final test run:
`ctest -R "^(core\.section_edit|workspace\.section_ops_undo|gui\.section_edit_panel)"`. By hand: open a song, Section editing, choose a verse,
"Delete with its bars", Preview, Commit, then Undo once: the song is as before.
