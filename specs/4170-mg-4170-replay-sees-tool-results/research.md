# Research: MG-4170

## R1 Change requestHash for everyone, or version it?
- Decision: a versioned overload. Version 1 stays the meaning of `requestHash(r)`; the session audit uses version 2.
- Rationale: requestHash(r) is also an identifier in provider-run manifests (studio_provider.cpp:379), album bible
  records (studio_album_bible.cpp:129/191, album_bible_arm.cpp:125, album_bible_call.cpp:58), the batch fingerprint
  (batch_send.cpp:116, which already adds tool parts itself) and workspace provider audit rows (provider_audit.cpp:95).
  Changing it would change recorded values (FR-006).
- Alternatives: change it in place (breaks comparisons with recorded values); a separate field-by-field compare in the
  replay (no fingerprint for the record, so AC-2 is not met).

## R2 Keep tool-free fingerprints equal?
- Decision: version 2 adds tool keys only for turns that have tool calls or results.
- Rationale: AC-3; tool-free records written before and after compare equal, and the recorded values of tool-free
  requests are unchanged.

## R3 Where does a person see the version?
- Decision: in each audit record (`request_hash_version`) and in the divergence message.
- Rationale: the audit file is what a person passes to `--provider replay:`; the export (`studio audit export`) holds no
  hashes and stays unchanged.

## R4 User's way
- Decision: `studio role run <role> --provider replay:<audit>` runs one tool loop on the replay provider
  (studio_roles.cpp:233). The test records the audit with the library's RecordingProvider (no product command writes
  audits yet; MG-4171), building the same first request the role run builds.

## R5 A redacted recording (2026-12-23)
- Decision: keep the comparison and name the redaction in the message.
- Rationale: the private value is gone from the recording, so the replayed request can't have the recorded fingerprint.
  Whether the song changed as well can't be told apart, so the message says "can differ", not "only because".
- Alternatives: record a third fingerprint over the redacted request and accept a match (the replay would run on, but it
  adds a recorded field; a wish for a later id, if a person needs it); compare such records in version 1 (would serve
  answers to a changed tool result again, the fault of this feature).
