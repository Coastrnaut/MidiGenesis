# Data model: MG-376 Session integration gate

No migration; nothing new is stored. The gate reads existing records only.

## Expected states (per mode)

| Task | Before crash | After reopen + recovery | After the person's actions |
|---|---|---|---|
| form, harmony, motif | succeeded | succeeded | succeeded |
| bass@s01 | guided: waiting_approval (result stored); collab/auto: running (result stored) | guided: waiting_approval; collab/auto: interrupted | guided: waiting_approval (stale approval refused); collab/auto: running -> held for review (waiting_approval) |
| bass@s02 | running, request dispatched | uncertain (request unknown) | queued (request abandoned by the person) |
| bass@s03 | running | interrupted | queued, provider profile switched (assignment version 2) |
| others | queued | queued | queued |

Session status: active -> interrupted (recovery) -> active (person's resume).

Census: attempts unchanged by reopen/recovery/switch/resume; the dispatched attempt becomes uncertain, then cancelled
(abandoned; keeps counting its reservation).
