# Quickstart: check MG-4465 (offline, offscreen)

1. `ctest --preset windows-msvc-release -R "^backlog\.mg_(4465|4457)\."`.
2. Expected: after Save As new.mgproj and Undo past the approval, Save asks; new.mgproj and old.mgproj unchanged in every ending; edits after the approval keep
   new.mgproj.
