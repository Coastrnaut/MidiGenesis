# Contract: MG-559 kill points of fault_dispatch_child

`fault_dispatch_child <song-folder> <point>` (MG-558 contract: specs/558-mg-558-crash-before-dispatch/contracts/crash-harness.md)
gains:

- `in-call`: the scripted adapter's after-line hook prints READY (transport attempt recorded, no answer returned).
- `response-before-receipt`: inside the journal sender callback, after the chain returned an ok answer: READY.
- `receipt-in-transaction`: after the dispatch returned, the helper builds the proposed envelope (one unlocked Bass note
  changed), prints `ACK` with `proposedEnvelopeHash`, installs the statement hook and calls recordReceipt; the hook prints
  READY before the COMMIT statement runs and blocks.

Exit codes unchanged (2 usage or unknown point, 1 error, 3 point not reached).
