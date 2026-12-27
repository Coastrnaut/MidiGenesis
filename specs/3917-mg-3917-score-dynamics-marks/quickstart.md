# Quickstart: Score dynamics marks (MG-3917)

Build and run the test from the slot root:

```sh
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^backlog\.cap_0501\.ac02_"
```

Expected: `musicxml_expression_marks_check: OK`. The fixture score holds 1 crescendo, 2 pedal starts, 2 pedal stops and 1 "rit.",
passes the structure check and reads back without error. A song without controllers keeps its score bytes. The planted fault
`marks-missing` (wedges removed from the score) is refused.

Touched-area run: `^(export\.|musicxml\.|backlog\.cap_0173\.|backlog\.cap_0500b\.|backlog\.cap_0502\.|.*fidelity)` plus
`governance.gate_core_step_dropped_list`.
