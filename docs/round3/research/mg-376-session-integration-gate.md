# MG-376 Session integration gate: research notes

Round 3 research note. No new source; the gate reuses S744 (event sourcing: rebuild state from the durable record;
replay must not resend external messages), S743 (single writer), S556 (idempotency keys: repeating a request is an
explicit decision) and S520 (optimistic offline lock: writes prepared against an older version are refused).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S744 | Event Sourcing | How it Works; External Updates | State is rebuilt from the stored events; replay must not resend messages. | Compare a canonical fingerprint of the durable session before and after a crash, and count requests to prove reopening sends nothing. | Compare in-memory objects. | `session_gate_check`, `test_session_gate_sqlite`. |
| S520 | Optimistic Offline Lock | Pattern description | A write prepared against an older version is refused. | A result made before the person's manual edit is refused (guided) or held (collaborative/autonomous); the edit stays committed. | Last writer wins. | scenario manual-edit step. |
| S556 | Idempotency-Key header draft | 2.6-2.7 | Repeating a non-idempotent request needs care and an explicit key. | The unknown request after the crash stays the person's decision; abandoning it keeps its possible charge counted. | Automatic re-send on reopen. | scenario recovery and abandon steps. |

Gate result (mock-free, offline; evidence `.autonomy/evidence/MG-376/`): for the guided, collaborative and autonomous
modes, on the in-memory store and on a real SQLite file with real close and reopen: identical task ids and keys and
byte-identical committed versions after the crash; the dispatched request becomes unknown (no re-send, census
unchanged); recovery is idempotent; a person-only provider switch creates assignment version 2 (agent and invalid
profile refused); abandoning the unknown request and resuming send nothing; a stale result never overwrites the
person's edit; main is untouched in collaborative and autonomous mode; a read-only second instance computes recovery
without storing it.

Limitations: the process-kill crash matrix itself is MG-339/MG-346 (not repeated); no provider, no human evaluation.
