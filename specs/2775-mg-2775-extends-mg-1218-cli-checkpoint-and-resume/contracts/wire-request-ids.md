# Contract: request ids on the real_validation wire log

| Line (`event`) | `request_key` | `attempt` | Written when |
|----------------|---------------|-----------|--------------|
| `dispatch` | checkpoint key | `--attempt` | a request is started (checkpoint in use) |
| `result` | checkpoint key | `--attempt` | its outcome is known |
| `replayed` | checkpoint key | `--attempt` | a single-turn answer is served from the checkpoint |
| `loop_replayed` | checkpoint key | `--attempt` | a CLI loop is served from the checkpoint |
| `uncertain_not_resent` | checkpoint key | `--attempt` | a request dispatched earlier without an answer is refused |
| `replay_refused` | checkpoint key | `--attempt` | a saved answer belongs to a different request |

Without a checkpoint: neither field is written. The send id `id` is unchanged. Both fields are listed in
`kWireDispatchOptionalFields` and `kWireResultOptionalFields` (tests/tools/real_validation.h) and in "Recorded fields" of
docs/guides/privacy-security.md (checked by docs.audit_fields).
Test: `backlog.r8_502.ac01` (`mg_qt_tests test_real_validation_cli stableRequestIdsAcrossResume`).
