# Quickstart

1. Build `mg_core_tests` and `mg_studio_tests` (Release, build token).
2. `ctest --preset agent-ninja-release -R "^(core\.section_fill|gui\.insert_fill_preview_keep_undo)$"`: both pass.
3. By hand: open a song with sections and drums, Arrange workspace, click a section on the timeline, View > Panels >
   Section inspector, **Preview fill**, look at the piano roll, **Keep fill**, then Edit > Undo.

Planted failure: apply the result inside `previewFill()`; `gui.insert_fill_preview_keep_undo` must fail at "the song is
unchanged by the preview".
