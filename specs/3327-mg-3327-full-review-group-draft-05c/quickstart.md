# Quickstart: MG-3327

1. Build through the build token: `cmake --build --preset agent-ninja-release`.
2. `ctest --preset agent-ninja-release -R "^(backlog\.mg3327\.|cli\.studio_preview_outcomes$)"`.
3. By hand: `midigenesis studio preview outcomes --input a.mgl --input b.mgl --input silent.mid --json`. Expect `reference`,
   then one of `identical` or `changed` (with `changed_in`), then `silent`, and exit 0.
