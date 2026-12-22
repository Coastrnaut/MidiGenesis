# Quickstart: MG-2719

```sh
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_446\.|core\.r6_boundary_transitions|governance\.r6_boundary_transition_heldout)"
```
Expected: `mg2719_regen_form_check ac01: OK`, `... ac02: OK`, held-out guard exit 0.
