# Quickstart: MG-4362

Offline. Build Release (agent presets); run the eight tests named in spec.md (GUI ones with QT_QPA_PLATFORM=offscreen); each planted fault fails.
The lead checks the MG-2980 and MG-105 notes in the ledger.

US3, Models panel (built 2026-12-25), offscreen with a made-up store: `ctest --preset agent-ninja-release -R "^backlog\.mg_4362\..*$"`.
`test_provider_panel` is not part of this: it writes to the real credential store of the computer and runs only in the gate until MG-4831 has joined.

| Plant | Red |
|-------|-----|
| the delete's result is dropped (as before) | `backlog.mg_4362.failed_delete_says_why`, `unreadable_store_says_why` |
| a delete that only claims to work is believed | `backlog.mg_4362.claimed_delete_is_not_believed` |
