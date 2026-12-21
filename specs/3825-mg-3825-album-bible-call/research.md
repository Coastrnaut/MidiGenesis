# Research: Album bible call

## R1 How is approval bound to the text?

- **Decision**: the code is a SHA-256 over the kind of call, the receiver (class, name and hash of its file) the hash of the
  request (text, model label, reply limit), the token of the album revision and the number of stored opinions.
- **Rationale**: any difference changes the code, so an approval cannot be used for something else. A stored
  bible or opinion changes it too, so a code is used up without a list of used codes.
- **Alternatives considered**: a stored one-time ticket. It adds state, and the budget already limits how many calls are made.

## R2 Which pipeline makes the call?

- **Decision**: the one of `studio provider send`: consent, budget reservation, exactly one call, settlement.
- **Rationale**: it already refuses real models and never sends again.
- **Alternatives considered**: calling the provider directly. It would need a second copy of the consent and budget rules.

## R3 How is the reply checked?

- **Decision**: the reply's bible is put into a copy of the stored album, and the whole copy is read back and checked by the album's
  own reader. Only that copy can be stored.
- **Rationale**: one set of rules, and a motif that a song slot states is checked too.
- **Alternatives considered**: a second reader for a bible alone. It could accept what the album refuses.

## R4 Where do opinions live?

- **Decision**: an event `album.opinion` of the workspace, beside the events of the album.
- **Rationale**: the album reader takes only its own events, so an opinion cannot become part of an album. Events are only added.
- **Alternatives considered**: a field of the album. Then an opinion would make a new album revision.
