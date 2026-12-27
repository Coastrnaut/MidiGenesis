# Quickstart: MG-2989

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.cap_2989\..*|backlog\.r8_518\.ac01|gui\.menu_letters_free)$" -j 8
```
Expected: all pass. By hand: open the composition wizard, move Creativity with the arrow keys (three stops, named), move Complexity (steps of 5, the range text next to it).
