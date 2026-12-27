# Quickstart: MG-3017

1. Build `mg_core_tests` through the build token (`--target mg_core_tests`).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3017\."`: three passes.
3. By hand: `midigenesis_ws studio branch diff --from <before> --to <after> --request-tracks 5 --request-bars 9-16 --input <song> --json`; `locks` lists each locked track identical, `request.took_effect` is true and `changed_outside` 0.
