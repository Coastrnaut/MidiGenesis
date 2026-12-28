# Quickstart: check MG-4319

Build `mg_studio_tests` and `mg_core_tests`. Everything runs offscreen with a scripted model; nothing is sent over a network.

1. `ctest --preset agent-ninja-release -R "^backlog\.mg_4147\."`: the resumed run whose new draft can't be stored (three cases), the approval that
   stores its draft first, and MG-4147's own cases.
2. `ctest --preset agent-ninja-release -R "workspace_revision_metadata"`: `edited` for the same music with a lock, and for a changed note.

Each fault of SC-005, put back alone, turns one of these tests red; see [tasks.md](tasks.md).
