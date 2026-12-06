# Quickstart: MG-761

```bash
ctest --preset agent-ninja-release -N -R "^(core\.r6_auto_stop_rules|core\.r6_auto_anytime_curve)"   # Total Tests: 2
ctest --preset agent-ninja-release --timeout 900 -R "^(core\.r6_auto_stop_rules|core\.r6_auto_anytime_curve)"
```

Expected: both pass; `core.r6_auto_stop_rules` prints one line per rule (rule, predicted and actual stop iteration).
Evidence: `.autonomy/evidence/MG-761/anytime-curves.jsonl` (one curve per scripted run) and the ctest log.
