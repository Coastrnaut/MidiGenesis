# Quickstart: MG-1530

Build `midigenesis` and `mg_core_tests`, then:

    ctest --preset agent-ninja-release -R "^backlog\.cap_0175\."

Expected: ac01..ac04 pass. By hand: `midigenesis generate --preset <p> --boundary-melody --out song.json`, then
`midigenesis export song.json --dir out --no-audio` prints `export_summary: ...`.
