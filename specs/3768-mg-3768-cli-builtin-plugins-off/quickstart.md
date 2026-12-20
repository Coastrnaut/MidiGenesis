# Quickstart: verify MG-3768

1. Build the CLI test targets (agent build through the token):
   `cmake --build --preset agent-ninja-release --target test_claude_cli_invoker test_claude_cli_flags test_claude_cli_stream test_claude_cli_preflight test_claude_cli_provider test_real_validation_cli`
2. Run them: `ctest --preset agent-ninja-release -R "claude_cli|real_validation_cli|provider_factory" --timeout 900`.
3. Expected: the invoker test finds the settings text of [contracts/settings-text.md](contracts/settings-text.md) after
   `--settings`, the settings-text test checks the six names set false and `disableAllHooks` true, and the stream test's
   `void_plugins.jsonl` case still voids with rule `plugins` (AC-1).
4. AC-3: `git grep -n "plugin disable"` under src/ finds nothing, and no code path writes a settings file.
