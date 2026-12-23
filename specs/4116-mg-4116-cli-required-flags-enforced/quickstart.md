# Quickstart: checking MG-4116

Build the targets of the touched tests through the build token, then:

```
ctest --test-dir build/windows-msvc-ninja -C Release -R "^(core\.claude_cli_.*|test_claude_cli_studio_route|cli\.factory_.*|tools\.real_validation.*)$" --timeout 900
```

Expected: the stand-in with `FAKE_CLAUDE_HELP=no_flag:--no-session-persistence` is refused with `cli.flags_missing` in
the studio and the factory and starts no call; `FAKE_CLAUDE_HELP=fail` gives the unreadable-help refusal; the planted
removed table row fails the comparison; mg_real_run without `--cli-help` plans no `--max-turns`.
