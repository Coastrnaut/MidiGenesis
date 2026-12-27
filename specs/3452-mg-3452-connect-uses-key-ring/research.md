# Research: MG-3452

## R1 Which key bench and aisong use
- Decision: the same credential function as the Claude chain set-up (real_validation.cpp, "Round 6 key ring (chore
  C15)"): mock runs return the mock key `sk-ant-mock-c15-<label>000...`; real runs read the active label from
  Credential Manager through `makeKeyRingCredentialSource`.
- Rationale: AC-1 says "as bench and aisong do"; one path means one behaviour.

## R2 Active label
- Decision: the ring's active label after the credential check (the session's `activeLabel()`); when the source returns
  no key, connect records `keyring.no_usable_key` and sends nothing.

## R3 Logging
- Decision: `key` record = {source: "key ring", label, length, masked}; the key is registered as a session secret so the
  existing redaction covers error texts.
