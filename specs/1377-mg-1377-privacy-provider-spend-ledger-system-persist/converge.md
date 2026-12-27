# MG-1377 converge (storage part)

Date: 2026-12-25. Code commit: 5569891e8b (branch feat/group-22-ai-routes, merged with integ/rolling 635d5b5629).
Outcome: PART. The carry-over is stored and shown; the second paid attempt on the rollover key (sendCarryover, T005's
declaration, T008, FR-004..FR-006 attempt 2) is not built: it needs the owner's yes (lead brief).

| Id | Entry point | Registered test |
|----|-------------|-----------------|
| FR-001, FR-002 | src/ai/keys/key_ring.cpp creditExhausted overload (one `open` carry-over in the same ledger write as the credit_exhausted rollover) | backlog.cap_0091.ac01_credit_refusal_one_subsequent_key |
| FR-003 | key_ring.cpp KeyRolloverProvider::send: identity = requestHash(req, 2) (research R168: version 1 ignores tool calls) | same |
| FR-004..FR-006 | not built (second attempt waits for the owner) | none |
| FR-007 | uncertain outcomes and unconfirmed refusals store nothing; worst case stays reserved | backlog.cap_0091.ac02_timeout_never_replays |
| FR-008 | at most one carry-over per identity, open or used | backlog.cap_0091.ac01_credit_refusal_one_subsequent_key |
| FR-009, FR-010 | whole micro-USD; `carryovers` written only when not empty; old ledgers load and keep their bytes | backlog.cap_0091.ac03_integer_accounting_matches |
| FR-011 | no notice added (owner text) | none |
| FR-012 | keyRingView carryovers[] rows, no request hash | backlog.cap_0091.ac01_credit_refusal_one_subsequent_key |
| FR-013 | mock providers and planted keys only | all three |

Plants (C:/GIT/MidiGenesis-tmp/spec-handover/, against src/ai/keys/key_ring.cpp): planted-1377-hash-v1,
-unconfirmed, -second-carryover, -view-hash. Run: unconfirmed turned ac02 red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants2-red.log); the other three not run

Acceptance (seven fields):
```
PATH   none yet: the ring is reached through the paid-run driver's key ring, and the carry-over has no person-facing use until the second attempt is approved
INPUT  a scripted HTTP 400 spend_limit refusal with no usage on key A
SEES   the refusal keeps kind spend_limit and its code; the ring view lists the carry-over (from, to, state open, amounts)
STORED one carry-over in mg.keyring_ledger/1, written with the rollover
KILL   not applicable to this part (no new send)
NOT    a timeout: no carry-over, the worst case stays reserved on key A
TEST   backlog.cap_0091.ac01..ac03 (gate tier), ring level (rule 4: user path unmet)
```
Waits for owner: the second attempt itself; the FR-002 sentence naming the carry-over id in the refusal message; the
FR-011 notices; the wording of keyring.carryover_full. ac03 checks the next plain answered request on key b in place of
attempt 2. Checklist boxes are left to the outside reader.
