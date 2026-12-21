# Quickstart: MG-2122

Build and run (slot root, through the tokens):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target bass_guard_check melody_guards_check
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0505\.|core\.melody_guards$)"
```

Expected: `bass_guard_check: OK` (planted one-pitch and thinned regions flagged; every stored winner of the guarded
search keeps at least half its bass gene notes; the planted skipped-step report is caught) and `melody_guards_check: OK`
(table and guards-off digests unchanged).
