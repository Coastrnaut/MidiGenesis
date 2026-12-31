# Quickstart

Prerequisite: a Release build of `mg_core_tests` and `mg_studio_tests`. No connection is made; the models are MOCK.

1. Run `^(core\.(lock_send_check|ai_verbs|proof_e_flow|contextual_actions)|backlog\.mg_5098\..*|backlog\.mg4883\..*|backlog\.mg_4362\.unreadable_locks_no_unlock)$`.
   Expected: all pass.
2. Apply each plant, build, run the named test, take the plant back:

| Plant | Red test |
|-------|----------|
| 5098-new-song-says-unlock: the new-song refusal keeps the old text | `core.lock_send_check`, `core.proof_e_flow`, `backlog.mg_5098.*` |
| 5098-part-says-unlock: the refusal of a part keeps the old text | `core.lock_send_check`, `core.contextual_actions` |
| 5098-one-way-out-lost: the earlier version is not named | `core.lock_send_check`, `backlog.mg_4362.unreadable_locks_no_unlock` |
| 5098-locked-tracks-say-unlock: the earlier refusal of an action keeps the old text | `core.contextual_actions` |
