# Quickstart: MG-5334

Build `mg_core_tests` and `mg_studio_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg_5334|pianoroll_(focus|multiedit|create|expression)|layered_roll_(move|create|multiedit|gate)|composer_accessibility_ext|mg2662"
```

Expected: all pass. At the commit "MG-5334 mend test" core.pianoroll_focus and backlog.mg_5334.ac01_next_step are red (FR-006). At the commit "MG-5334 test" these are red: core.pianoroll_focus, core.pianoroll_multiedit, core.pianoroll_create,
core.pianoroll_expression, backlog.mg_5334.ac01_next_step and the locked case of test_layered_roll_move. See
[contracts/locked-track.md](contracts/locked-track.md).
