# Quickstart: Controller curves survive the MIDI file (MG-3918)

From the slot root, build `mg_core_tests` through the build token, then run:

```sh
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^backlog\.cap_0501\.ac0[34]_"
```

Expected: both pass. The touched-area run adds `smf|midi_|production|tuning` and `governance.gate_core_step_dropped_list`.
