# Quickstart: MG-1092

From the slot root (build token, below-normal priority):

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R ^^core\.r8_reliability_ -j 8 --timeout 900 & call exit %^errorlevel%"
```

Expected: 13 tests pass; each prints its counts. `core.r8_reliability_fault_map` prints rows by status and review
state (all `pending`). A planted map test refuses 4 of 4 maps naming the row.
