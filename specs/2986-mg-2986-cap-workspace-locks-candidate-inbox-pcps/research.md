# Research: MG-2986

## R1 Where the pair is stored
- Decision: two `candidates` rows with the same task and attempt, two pending `proposals`; links in provenance JSON.
- Rationale: no stored schema change (candidates.attempt is not unique); the inbox already lists pending proposals.
- Alternatives: a new column `alternate_of` (migration): rejected.

## R2 Validation of the alternate
- Decision: run the same validation as the main result (envelope encode, lock hash equal to base, no locked-note change,
  heard-as-before) before the write transaction; any failure refuses the whole landing.
- Rationale: an alternate must never bypass the lock rules; partial storage would break the "one unit" landing (MG-339).

## R3 Provenance links
- Decision: the journal parses each provenance object, refuses caller-written `source`, `alternate`, `alternate_of`,
  adds its keys and re-checks the 4000-byte limit.
- Alternatives: caller writes the links (rejected: ids are allocated by the journal).

## R4 Approving one
- Decision: no change to approval: an approval names one proposal; the other stays pending.

## R5 Split
- The role route that falls back (src/ai roles, slot 3) passes `nativeFallback` and the provider answer: follow-up id.
- Showing the pair side by side in the studio inbox: studio follow-up (slot 8).
