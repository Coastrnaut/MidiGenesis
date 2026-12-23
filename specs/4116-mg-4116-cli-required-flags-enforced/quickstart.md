# Quickstart: checking MG-4116

Build the targets of the touched tests through the build token, then:

```
ctest --test-dir build/windows-msvc-ninja -C Release -R "test_claude_cli|test_factory_claude_check|test_factory_ask|test_offline_stops_claude_code|test_cli_send_preview|test_cli_tool_loop|test_real_validation_cli|test_send_report|cli\.factory_" --timeout 900
```

Expected: the stand-in with `FAKE_CLAUDE_HELP=no_flag:--no-session-persistence` is refused with `cli.flags_missing` in
the studio, on the Run page, in the Ask view and by the command line's factory, and starts no call; a program replaced after
its check is asked again and refused, also in the middle of a factory run (`factory.claude_check`); `FAKE_CLAUDE_HELP=fail` gives the unreadable-help refusal; the planted
removed table row fails the comparison; mg_real_run without `--cli-help` plans and passes no `--max-turns`, and its tool loop still ends at the turn budget.
