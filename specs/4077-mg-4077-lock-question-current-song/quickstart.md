# Quickstart: MG-4077

Build `mg_core_tests` and `mg_studio_tests`, then run:

```powershell
ctest --preset agent-ninja-release -R "tempo_key_lock_warning|test_refused_edit_told"
```

Expected: all pass. See [contracts/answers.md](contracts/answers.md) for the messages.

## Planted faults

1. `StudioDocument::apply` without the comparison: `songChangesBehindTheQuestion` fails in both kinds of song (the old song is stored).
2. `StudioDocument::apply` without `locksAllow`: `changedKeyOverLocks` fails (the refusal costs the waiting edits).
3. `tempoKeyLockWarning` sets the mark for unreadable locks for every edit: `core.tempo_key_lock_warning` fails.
4. The main window without the question: `changedKeyOverLocks` fails.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4077-results.md`.
