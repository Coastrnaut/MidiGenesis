# Quickstart: check the lock rule in both forms

1. Build `mg_core_tests` and `mg_studio_tests` (preset `agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^(core\.lock_rule|test_classic_lock_rule|test_tempo_key_lock_warning)$"`: all pass.
3. `ctest ... -R "^core\.(locked_bars_workspace|section_lock_notes|locks_before_saving|workspace_service)"`: song folders
   answer as before.
4. By hand: open a project, lock a section, move one of its notes in the roll: refused with the section's name.

The answers are in [contracts/lock-rule.md](contracts/lock-rule.md).
