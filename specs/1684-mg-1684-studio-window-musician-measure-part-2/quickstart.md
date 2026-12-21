# Quickstart: MG-1684

Build `mg_studio_tests` and `mg_core_tests`, then run (offscreen):

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0243\.ac02_composer_next_action_matches_state|shell\.simple.*|gui\.simple_mode.*)$"
```

Expected: the new test prints each state with its offered action and "clip findings 0".
