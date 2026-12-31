# Quickstart: MG-3939

Build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "api_verb_route|verb_reply_kept|test_ai_verbs_gui|cli_send_preview|claude_cli_studio_route|brief|proof_e|simple_mode"
```

Every AI here is a stand-in; nothing is sent.

Expected: all pass. The six cases of SC-001 are the rows of `test_verb_reply_kept`.

Planted faults, taken back afterwards:

1. The panel clears the kept text after a refusal: the six rows fail. In the merged code (amendment 001): apply
   `MidiGenesis-tmp/spec-handover/nf3-plants-2026-12-30/planted-3939-sc005-panel-forgets.patch` (SC-005).
2. (Taken out by amendment 001. The API route saves its replies again since MG-5231, which has its own planted faults.)
3. `mayLoseReply()` always says yes: the cases for closing and for the next send fail.

Each result is one line beside its tick in tasks.md (test name and log); the logs stay outside the repository.
