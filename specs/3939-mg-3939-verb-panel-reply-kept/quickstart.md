# Quickstart: MG-3939

Build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "api_verb_route|verb_reply_kept|test_ai_verbs_gui|cli_send_preview|claude_cli_studio_route|brief|proof_e|simple_mode"
```

Every AI here is a stand-in; nothing is sent.

Expected: all pass. The six cases of SC-001 are the rows of `test_verb_reply_kept`.

Planted faults, taken back afterwards:

1. The panel clears the kept text after a refusal: the six rows fail.
2. The API route does not save the reply: the rows with the API connection fail on the place, and so does the check of the route.
3. `mayLoseReply()` always says yes: the cases for closing and for the next send fail.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3939-results.md`.
