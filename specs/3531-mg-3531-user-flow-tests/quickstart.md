# Quickstart: MG-3531 first slice

From the slot root, after a Release build (agent-ninja-release):

```text
ctest -C Release -R "^(docs\.user_flows|docs\.failure_paths|core\.propose_change_fuzz|core\.propose_change_fuzz_planted|test_layered_roll_move|studio\.startup_workspace)$" --output-on-failure
```

Expected: all pass. `docs.user_flows` prints 8 covered, 11 open. `docs.failure_paths` reports 32 of 33 paths covered.

Planted run of the piano-roll test (must fail):

```text
set MG_3531_PLANT=phantom
mg_studio_tests test_layered_roll_move lockedRefusalAddsNoUndoStep
```

## Evidence

(filled in at implement)
