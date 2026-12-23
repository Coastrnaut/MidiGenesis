# Quickstart: MG-2471

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_198\.ac01$|^core\.parallel_roles_standalone$"
```
Expected: `edit_transaction_scope_check: OK`; the MG-373 check passes unchanged.
