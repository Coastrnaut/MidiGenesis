# Quickstart: MG-3321

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.mg3321\.|cli\.mg3321\.|core\.prompt_key|cli\.prompt_)"
```

Expected: the check prints `instrument_request_check: OK`; the CLI tests match the lines of contracts/instrument-lines.md.
