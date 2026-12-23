# Research: MG-4186

## R1 Where to set aside a damaged record
- Decision: in CandidateFlow::reload, at each per-record failure (blob get, JSON parse, flowCandidateFromJson, id
  mismatch, CandidateStore::restore), record a DamagedCandidate and `continue`.
- Rationale: these are exactly the returns that today fail the whole list (candidate_flow.cpp:229-234, :272). Failures of
  the store as a whole (read(), eventsFor, snapshot) still return (FR-008).
- Alternatives: a separate scan function (duplicates the fold); skipping silently (fails FR-002).

## R2 The number
- Decision: the 1-based position of the record's first kept event among the branch's kept records, in event order,
  counting readable and damaged ones (discarded ones keep their number but are not listed).
- Rationale: stable across readings while nothing new is kept; matches "kept candidate N" a person can count.

## R3 Refusing apply and discard
- Decision: no change to apply or discard (other agents' code). A damaged record is not in the usable list or the store,
  so both refuse with `candidate.unknown`; the tab disables both buttons for a damaged row and names the damage.
- Alternatives: a new `candidate.damaged` code in apply (would edit slot 4's lines).

## R4 Command
- Decision: `midigenesis_ws candidates DIR [--branch B] [--json]`, read-only store, CandidateFlow::open on the read-only
  service; exit 0 when read, the shared open-failure exits otherwise.
- Rationale: no command lists kept candidates; MCP's candidate.list is session candidates (out of scope).

## R5 Words without stored bytes
- Decision: the words are fixed per code ("the saved record cannot be fetched", "the saved record is not a readable
  candidate", "the saved record names another candidate or no longer matches its scores", "the saved record cannot be
  restored") plus the error's own message only for store and restore codes, which never quote record bytes.
