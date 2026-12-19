# Research: Issue report keeps heard excerpt (MG-1512)

## Writer

- Decision: mg::factory::appendEvent with kind `listen` (person, no files): the record API keeps the chain, the time and the secret scan.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: A separate issues file (a second history beside the record).

## Revision

- Decision: The `files` entry of the last `step` event named `midi` (path and after sha256); disk bytes must match.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Hash whatever song.mid is newest on disk (may be unrecorded).

## Song length

- Decision: readSmf + smfToComposition, then timeMap.tickToSeconds(endTick()).
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: A fixed tempo of 120 (wrong for most songs).
