# Quickstart: MG-4362

Offline. Build Release (agent presets); run the eight tests named in spec.md (GUI ones with QT_QPA_PLATFORM=offscreen); each planted fault fails.
The lead checks the MG-2980 and MG-105 notes in the ledger.

US3, Models panel (built 2026-12-25), offscreen with a made-up store: `ctest --preset agent-ninja-release -R "^backlog\.mg_4362\..*$"`.
`test_provider_panel` is not part of this: it writes to the real credential store of the computer and runs only in the gate until MG-4831 has joined.

| Plant | Red |
|-------|-----|
| the delete's result is dropped (as before) | `backlog.mg_4362.failed_delete_says_why`, `unreadable_store_says_why` |
| a delete that only claims to work is believed | `backlog.mg_4362.claimed_delete_is_not_believed` |

US2, US5, US6, US7 and US8: `ctest --preset agent-ninja-release -R "^(backlog\.mg_4362\..*|core\.factory_drills)$"`, GUI tests offscreen.

| Plant | Red |
|-------|-----|
| the role always "spoke" / a thrown-away answer counts as used / an old record says no | `backlog.mg_4362.critique_spoke` |
| the record is written after the send | `core.factory_drills` |
| the settings hide a changed text / no setting is named | `backlog.mg_4362.replay_names_setting` |
| the old "unlock" text in one of the five messages / the cause is lost before the repair message | `backlog.mg_4362.unreadable_locks_no_unlock` |
| a second question / the refusal without its reason | `backlog.mg_4362.song_changed_refusal_shown` |
