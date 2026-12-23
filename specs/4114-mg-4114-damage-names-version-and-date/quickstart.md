# Quickstart: damage messages name the version

Build: `--target mg_core_tests mg_qt_tests mg_studio_tests midigenesis_ws`.

Run: `ctest --preset agent-ninja-release -R "^(backlog\.mg_4114\..*|core\.damage_context)$"`

Each test plants one changed byte in a stored object, then reads the message:
1. core: newest version and count (3 versions share the music).
2. command line: `validate` and an `export` refusal name version #N, its date, its name and "its music"; exit 5 and the code
   as before.
3. The `studio` command and the song tools of `midigenesis_ws_mcp --workspace DIR`: the error message has the same words.
4. studio window: opening the song shows the same words.
Planted fault: drop the words (hash only); every test fails.
