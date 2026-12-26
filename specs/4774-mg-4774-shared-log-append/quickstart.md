# Quickstart: MG-4774

From the work copy, with the developer environment and the token wrappers of CLAUDE.md:

```text
cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
ctest --preset agent-ninja-release -R "^(core.shared_log|ai.call_identity|core.budget_journal_faults|core.cli_send_guard|.*send_rights.*|.*revision_store.*)" -j 8 --timeout 900
mg_core_tests shared_log_check bench <folder>
```

Expected: `shared_log_check: OK`; 1600 whole lines from 8 programs; exactly one correction in each of 20 races; a new line after a half line can be read. `bench` prints the time per line for the plain append and for the
shared step; run it on a build before and after the change (SC-004).

Also build `mg_qt_tests`, `mg_studio_tests` and `midigenesis_studio_core`, and run `test_claude_cli_other_model`, `test_claude_cli_studio_route`, `test_claude_cli_usage_reader`, `test_verb_reply_kept`, `test_private_marks_panel` and `cli.proof_d_record`.
