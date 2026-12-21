# Quickstart: MG-3038

Build `mg_core_tests mg_studio_tests midigenesis_ws`, then:

    ctest --preset agent-ninja-release -R "^(backlog\.mg_3038\.|gui\.album\.inspector_album_id)"

- `backlog.mg_3038.ac01_same_album_id`: an offline album run with two tracks; branches, versions, run history and record show one id; a new album revision keeps it; without an album nothing is added.
- `backlog.mg_3038.ac01_other_album_id_refused`: a planted other id and a planted missing id are named.
- `gui.album.inspector_album_id`: the inspector shows the same id.
- `backlog.cap_0218.ac03_album_loop_panel_live` and `test_album_loop_panel`: the album loop panel names the same id after a run.

## Fail-check (2026-12-21, on the branch merged with batch E)

- The album left out of `branch list` and `revision show`, and its rows left out of the inspector: `ac01_same_album_id` and `gui.album.inspector_album_id` fail.
- The id left out of the album loop panel: `test_album_loop_panel` and `backlog.cap_0218.ac03_album_loop_panel_live` fail.
- The comparison of the places drops its findings: `ac01_other_album_id_refused` fails (another id, no id and an unlisted track branch are accepted).

Afterwards the code was restored, rebuilt and the tests passed again.
