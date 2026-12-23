# Quickstart: MG-3909 validation

Prerequisite: a Release agent build (`build/windows-msvc-ninja/Release`). Only the planted fake claude and planted
files are used; never the real CLI.

1. `ctest --preset agent-ninja-release -R "^core\.factory_model_alias$"`: arm validation, args opt-in, stream family
   checks, the in-process boundary run, consent acceptance and the package scan over planted files.
2. `ctest --preset agent-ninja-release -R "^cli\.factory_model_alias$"`: midigenesis_ws plans an alias arm (plan line
   shows `alias: opus`), sends cell 1 with a 5-5 fixture and cell 2 with a 5-6 fixture (fixture sequence), pauses with
   `factory.model.resolved_changed`, sends cell 3 only after a new consent, and `factory models --claude <planted>`
   lists the planted ids with no start of the fake.
3. Regression: `ctest -R "factory|cli_send|cli_args|cli_usage|mg3769|mg3773"` and
   `^governance\.(interface_index|r6_test_honesty)$`.

Manual (owner side, not run by agents): `midigenesis_ws factory models` on the installed CLI shows `alias opus: likely
claude-opus-5-6` on 2.1.355.
