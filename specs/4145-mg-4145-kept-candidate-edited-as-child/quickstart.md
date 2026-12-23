# Quickstart

Build: `--target mg_qt_tests mg_studio_tests midigenesis_ws` (after a configure).
Run: `ctest --preset agent-ninja-release -R "^backlog\.mg_4145\."`
1. Command line: keep a candidate, export it as JSON, change one note in scope, `candidate edit` -> child names parent;
   parent and song unchanged; a locked-note change and an out-of-scope change are refused, nothing kept.
2. Studio: the tab's Edit as child opens the window; a note change and Keep as child -> the tab lists the child; the same
   two refusals in the window.
Planted: keepEdit not called (child never kept), and the store check bypassed; both fail.
