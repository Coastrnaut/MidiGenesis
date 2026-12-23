# Research: MG-1311

## R1 How a part's origin is known
- Decision: from the candidate's stored provenance profile. An earlier provider part has the provider's profile; a part
  made after "Continue offline" has `offline`.
- Rationale: provenance is written when the candidate is stored and never changes. Clock comparisons between the
  candidate time and the switch time would be fragile.
- Alternatives: the attempt id (offline parts may still record attempts); creation-time order.

## R2 Finding the drafts at erase time
- Decision: inside the erase write transaction, read every checkpoint (new `checkpoints()` reader), each one's draft
  blob, and look for the description bytes. Record the holders, then erase.
- Rationale: after the erase the words are gone, so the list can only be built first. Using the same transaction means
  the list and the erase land together.
- Alternatives: a separate read before the transaction. A draft saved in between could then be missed.

## R3 Where the list lives
- Decision: an append-only event `composer.prompt_erased`. No new column and no migration.
- Rationale: events are append-only and already replayed by readers, and old songs simply have none.
