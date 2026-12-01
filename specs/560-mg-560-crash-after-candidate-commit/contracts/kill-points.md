# Contract: MG-560 kill points

## fault_dispatch_child (MG-558/559 contract) gains

- `receipt-committed`: the statement hook prints READY (payload = the ACK before the receipt) in the After phase of the
  receipt's COMMIT statement and blocks.
- `receipt-returned`: after recordReceipt returned: READY with the fingerprint and the receipt's candidate/proposal ids.

## fault_candidate_child <song-folder> count | kill <transaction> <before|after> | returned

- Creates the guided-session song (fault_session_setup.h), prints `ACK <json>` (fingerprint + session id), then stores one
  scripted bass_specialist result for bass@s01 with storeIngestedCandidate.
- `count`: prints `TX <transaction> <statement index of its COMMIT>` per write transaction and `DONE <json>`; exit 0.
- `kill`: blocks at the COMMIT statement of `<transaction>` (before it runs or after it ran) and prints READY.
- `returned`: READY with the fingerprint, the candidate record hash and the session id.
- Exit codes: 2 usage, 1 error, 3 point not reached.
