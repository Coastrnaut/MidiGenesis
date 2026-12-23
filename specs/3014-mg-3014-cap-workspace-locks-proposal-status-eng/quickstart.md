# Quickstart: MG-3014

1. Build `mg_core_tests` through the build token (agent preset, `--target mg_core_tests`).
2. Run `ctest --preset agent-ninja-release -R "^backlog\.mg_3014\."`.
3. Expect three passes: the planted song's decision/change pairs match (ac01), the planted collapsed report is rejected (ac02), list, show and the core report agree (ac03).
4. By hand: `midigenesis_ws studio proposals list --input <song> --json` shows `state` and a separate `change.kind` per proposal; the workspace's version and event counts are unchanged afterwards.
