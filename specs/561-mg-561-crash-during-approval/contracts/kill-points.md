# Contract: fault_approval_child

`fault_approval_child <song-folder> count | kill <transaction> <statement> <before|after> | ack`

- Builds the guided-session song (tests/fault/fault_session_setup.h), stores one scripted MG-363 candidate for bass@s01,
  moves the task to waiting approval, prints `ACK <json>` and approves the inbox's patch item as the person.
- `count`: `STMT <transaction> <statement> <verb>` for every statement of every write transaction of the approval
  (counted from 1 per transaction; COMMIT included), then `DONE <json>` (fingerprint after the approval); exit 0.
- `kill`: blocks in the statement hook at that statement, before it runs or after it ran; prints `READY kill <json>`.
- `ack`: prints `READY ack <json>` after the approval returned.
- Exit codes: 2 usage, 1 error, 3 point not reached.
