# Research: MG-3449 send rights prompt

## R1. What marks imported material

- Decision: the song's `source` metadata `smf-import` or `song-text-import`, read by `mg::readFromFile`
  (`include/midigenesis/core/provenance_rights.h`, MG-1060, MG-3545).
- Rationale: it is the only existing import marker; it survives edits in the workspace, so an edited import still asks.
- Alternatives: a per-track third-party marker (none exists today; out of scope, spec Assumptions); `source.rights`
  `owned-shareable` as a skip (rejected: a study marking is not a send confirmation, and skipping would be a silent
  default).

## R2. Where the question is asked

- Decision: in the verb panel's `confirmSend`, on the GUI thread, before the worker thread starts; a runner seam lets
  tests answer. Default modal box: Yes and No, No the default and the escape button, an accessible name.
- Rationale: the panel is the one place every verb send passes; asking there covers the Claude API, Claude Code and
  model-provider routes alike.
- Alternatives: inside each transport (three copies of a dialog, and the CLI one already opens its own window).

## R3. Defence in depth

- Decision: a Qt-free `checkSend(request)` that each transport runs first; it refuses an imported request whose
  confirmation is missing or names another request text sha256.
- Rationale: acceptance AC-2 asks that a mock-provider test fails if imported material is sent without confirmation; a
  check in the transport is what such a test exercises, and it guards future callers.

## R4. Where the record lives

- Decision: `send-rights.jsonl` in the route's per-song record folder, one durable line (`platform::appendDurable`)
  written by the transport before its route runs.
- Rationale: "recorded with the request" and "separate from send consent": the line sits beside the call records but in
  its own file, so consent files and call record bytes are unchanged.
- Alternatives: a field in the call record (changes the call record schema and own-song bytes; rejected by FR-009).

## R5. Score hash

- Decision: the request's existing `baseScoreHash` (the canonical event hash already sent as `BASE ... score=`).
- Rationale: no new hashing; the record ties the answer to the exact notes sent.
