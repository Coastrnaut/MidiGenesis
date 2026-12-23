# Quickstart: MG-2445

Build and run the acceptance test (from the slot root, through the tokens):

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_172\."
```

Expected: `backlog.r8_172.ac01` passes and prints `mg2445_large_import ac01: OK`.

Planted fault: restore the MG-333 pass-through (`readFail` of `io.too_large`) or drop the stored-song check; the test
must fail. See [contracts/import-too-large.md](contracts/import-too-large.md).
