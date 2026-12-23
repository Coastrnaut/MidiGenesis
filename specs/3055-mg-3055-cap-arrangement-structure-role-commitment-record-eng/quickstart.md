# Quickstart: MG-3055

From the slot root, through the tokens:

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^orchestration\.role_commitments$"
```

Expected: `role_commitments_check: OK`, after lines `caught planted: all_met`, `caught planted: any_writer`,
`caught planted: missing_field_refused`.
