# Quickstart: MG-4159

Build `--target midigenesis_ws mg_studio_tests` (slot, build token). Run
`ctest --preset agent-ninja-release -R "^(backlog\.mg4159\.|gui\.merge\.)"` and the touched-area merge tests.

By hand: import a plan; `studio branch create --name alt`; change a chord, a section's energy and a setting on alt with
`midigenesis_ws command DIR --request change.commit.json`; `studio branch merge --from alt --branch main --dry-run --json`
lists `chord:...`, `section:...`, `setting:...` as taken; with `--track 2` each is in `left_out` as `outside_scope`.
