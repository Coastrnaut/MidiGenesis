# Quickstart: MG-5358

After a Release build on the lead's word:

1. `ctest --preset agent-ninja-release -R "core\.mg5358|cli\.recipes|backlog\.mg3485|backlog\.r8_004"`: all pass.
2. `midigenesis recipes show rnb_first_sketch`: the line has `key Eb major`.
3. `midigenesis recipes show rnb_first_sketch --json`: `"tonic": 3`, as before.

Red before the code: `core.mg5358.*`, `cli.recipes_show` and `cli.recipes_show_key.*` fail on the test commit alone;
`cli.recipes_show_json_key` passes before and after.
