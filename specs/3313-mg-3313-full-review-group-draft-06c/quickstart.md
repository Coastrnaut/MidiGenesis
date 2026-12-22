# Quickstart: MG-3313

From the slot root, through the build and test tokens:

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target fullsong_records_check
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.fullsong_records$"
```

Expected: the test passes; it prints nothing on success and names the failed check otherwise.
