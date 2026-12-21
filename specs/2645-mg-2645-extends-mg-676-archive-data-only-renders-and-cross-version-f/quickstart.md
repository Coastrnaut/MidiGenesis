# Quickstart

1. `midigenesis_ws import tests/fixtures/r6/main/songs/main-01.mgl --into <tmp>/song`
2. `midigenesis_ws export <tmp>/song --format archive --out <tmp>/song.mgarchive`
3. `midigenesis_ws check-archive <tmp>/song.mgarchive` prints "the archive is complete", one line per take and exits 0.
4. `midigenesis_ws check-archive tests/fixtures/r6/archive/v1-main-01.mgarchive --json` has `ok` true and `other_system` null.
5. `ctest --preset agent-ninja-release -R "^backlog\.r8_372\."`: five tests pass.
