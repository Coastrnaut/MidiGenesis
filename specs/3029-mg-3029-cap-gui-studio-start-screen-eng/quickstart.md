# Quickstart: MG-3029

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.cap_3029\..*|test_start_screen|gui\.menu_letters_free|test_keyboard_action_map)$" -j 8
```
Expected: all pass, offscreen, no provider call.
