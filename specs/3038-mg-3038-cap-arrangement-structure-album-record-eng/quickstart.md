# Quickstart: MG-3038

Build `mg_core_tests mg_studio_tests midigenesis_ws`, then:

    ctest --preset agent-ninja-release -R "^(backlog\.mg_3038\.|gui\.album\.inspector_album_id)"

- `backlog.mg_3038.ac01_same_album_id`: an offline album run with two tracks; branches, versions, run history and record show one id; a new album revision keeps it; without an album nothing is added.
- `backlog.mg_3038.ac01_other_album_id_refused`: a planted other id and a planted missing id are named.
- `gui.album.inspector_album_id`: the inspector shows the same id.
