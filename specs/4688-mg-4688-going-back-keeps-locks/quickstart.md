# Quickstart: validate MG-4688

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests -j 5
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^core\.(workspace_lock_going_back|workspace_lock_override_actor|workspace_history_integration_standalone)$" -j 8
```

Expected: all three pass. In `core.workspace_lock_going_back`: restore r1 over locked N refused; stale undo and stale
redo refused with stacks unchanged; lock-only undo/redo stored; message names N. In the override check: the studio
person's combined restore is refused and the script with the override is stored as `script:lock-override`. The history
run prints a non-zero going-back lock refusal count.
