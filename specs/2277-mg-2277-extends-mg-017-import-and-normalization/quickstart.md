# Quickstart: MG-2277

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_004\."
```

Expected: `mg2277_notation_correction ac01: OK`.

Planted controls: re-anchor by bar number instead of by tick (the tick comparisons fail); revert the MG-017 note pairing
(the importer checks at the start fail). See [contracts/notation-correction.md](contracts/notation-correction.md).
