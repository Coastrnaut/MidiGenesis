# Quickstart: The usage is shown before a send (MG-4439)

No provider is contacted; the program behind Claude Code is a stand-in.

```powershell
ctest --preset agent-ninja-release -R "^(test_cli_send_preview|test_verb_reply_kept|test_proof_d_cases|test_claude_cli_usage_reader|test_offline_stops_claude_code|test_local_only_stops_claude_code|test_claude_cli_studio_route)$"
```

Expected: all pass. The planted faults and the tests they must fail are in [tasks.md](tasks.md), Phase 6.

By hand: turn on Claude Code in AI settings, prepare a send in the tab **AI verbs** for a song that already has your consent, open the window and
wait until both figures are shown; press **Cancel**.
