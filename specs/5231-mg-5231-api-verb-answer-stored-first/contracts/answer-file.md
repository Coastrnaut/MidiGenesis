# Contract: the stored answer of a Claude API request of the AI verbs

## Files

See data-model.md. One file per text that came back; never replaced; `.used` once applied or kept, or once shown when there is nothing to apply.

## Texts the person sees and the proposed guide sentence

All of them, in one list, are in plan.md "Owner texts". The guide sentence waits for the owner's yes and is not in
docs/guides/privacy-security.md before it.

## Order of a send (adds step 5a to MG-4776's order)

5. Call the provider; no lock is held.
5a. Store the text that came back (this contract). A failure changes nothing else.
5b. Append the `answer` line (data-model.md); a failure changes nothing else.
6. Settle the reservation; write the closing line (unchanged).
