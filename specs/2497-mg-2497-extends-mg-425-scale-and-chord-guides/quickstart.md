# Quickstart: MG-2497

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.r8_224\.ac01|core\.pianoroll_guides|test_layered_roll.*)$" -j 8
```
