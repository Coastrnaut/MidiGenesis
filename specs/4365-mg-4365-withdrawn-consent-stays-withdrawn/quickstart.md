# Quickstart: A withdrawn consent never comes back by itself (MG-4365)

Two real processes on a temporary consent place, scripted providers, the planted Claude Code stand-in. Nothing is sent.

```powershell
ctest --preset agent-ninja-release -R "^(backlog\.mg_4365\..*|core\.mg4201_.*|test_consent|test_consent_gate|test_claude_cli_studio_route|test_api_verb_route)$"
```

Expected: all pass. Planted faults:

| Patch | Fails |
|---|---|
| `planted-4365-old-state-counts.patch` (today's write: the record is not asked) | `backlog.mg_4365.withdrawn_stays_withdrawn` |
| `planted-4365-window-asks-its-memory.patch` (today's Claude Code window) | `backlog.mg_4365.open_window_obeys` |
| `planted-4365-damaged-entry-skipped.patch` | `backlog.mg_4365.in_doubt_asks` |
| `planted-4365-lock-removed-by-name.patch` (today's removal) | `backlog.mg_4365.lock_has_an_owner` |
| `planted-4365-number-taken-twice.patch` | `backlog.mg_4365.no_withdrawal_is_lost` |
| `planted-4365-note-always-written.patch` | `backlog.mg_4365.bytes_as_before` |
| `planted-4365-command-only-clears-the-file.patch` (the command writes no entry; after the owner's yes) | `backlog.mg_4365.command_withdraws_all` |
| `4365-note-read-after-the-lock.patch` | `backlog.mg_4365.withdrawn_stays_withdrawn` |
| `4365-failed-withdrawal-keeps-the-consent.patch` | `backlog.mg_4365.no_withdrawal_is_lost` |
| `4365-closed-gap-outruns-withdrawal.patch` | `backlog.mg_4365.in_doubt_asks` |
| `4642-no-second-look.patch` | `backlog.mg_4365.lock_has_an_owner` |
| `4642-look-and-removal-are-two-steps.patch` | `backlog.mg_4365.lock_has_an_owner` |
| `planted-4365-command-hides-a-failed-write.patch` (after the owner's yes) | `backlog.mg_4365.command_names_what_was_not_stored` |
