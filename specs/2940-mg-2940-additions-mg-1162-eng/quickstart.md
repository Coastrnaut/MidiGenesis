# Quickstart: MG-2940

From the slot root:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_evidence
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^evidence\.reproduce_labels$"
```

Expected: `reproduce_labels.cmake: all cases ok`, every v1 case unchanged and every `v2-*` case ok.

Planted faults (local, reverted): explanation dropped; not-run reason not required; `none` tolerance rule removed. Each
fails the test.
