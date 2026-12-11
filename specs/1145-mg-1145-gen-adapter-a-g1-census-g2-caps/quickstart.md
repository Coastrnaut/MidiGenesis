# Quickstart: GEN adapter a, G1 census and G2 caps

Mock and no-send only. Never run on the frozen bin-root, the freeze worktree or the reserve-build binaries, and never
during a quiet window (E06, E13, E29, E41, E46, E49). A quiet window is active while the marker file
`.claude/worktrees/build-tokens/quiet-window` exists in the main checkout; protected roots are listed one absolute path
per line in that file or in the sibling `protected-roots.txt`. `MG_QUIET_WINDOW` and `MG_PROTECTED_ROOTS` are test
overrides only.

## Build and test (agent slot, through the build and test tokens)

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R ^gen\. -j 8 --timeout 900 & call exit %^errorlevel%"
```

Expected: `gen.census_digests` and `gen.serialized_caps` pass; then the regressions named in plan.md Technical Context.

## Take a census on the study build

```text
mg_real_run gen-census --out <run-folder>/gen-census.json <MG-1133 T-arm options>
```

Expected: exit 0, one JSON file; `failed_conditions` empty; every entry lists its tools with both digests. Running it
twice gives byte-equal files. Exit 5 means a limit or offerability failure (listed in the file); exit 7 means a quiet
window or protected path refusal (nothing written; the code is on stderr); exit 2 usage, exit 3 io (MG-1023 table).

## What research reviews

The census file and its `census_sha256`, pinned in the protocol; research alone decides GEN qualification (b85 §6.3).
