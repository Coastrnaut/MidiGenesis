# Research: MG-490 Audit persistence

## R1 What to record

- Decision: the MG-180 record fields (provider, kind, mock, model, schema/request/response hashes, tool names, stop
  reason, failure kind/code/status, redacted request id, usage) plus session label, role, profile id, attempt id,
  outcome and time. OWASP's logging guidance (S532) asks for when/where/who/what per event and for excluding session
  ids, tokens, passwords, keys and sensitive personal data; hashes stand in for content.
- Alternatives: storing the redacted request (rejected: that is a transcript, MG-491 opt-in only).

## R2 Result link

- Decision: the result is the content-addressed blob (MG-321); a link names it (must exist), optionally the candidate
  (must exist) and the revision (must exist). One link per entry. Lookup by result hash.
- Rationale: the blob hash is the exact identity of the music; re-hashing the stored bytes proves the match.

## R3 Append-only and integrity

- Decision: no update/delete port method except the one-time link; RESTRICT foreign keys keep referenced attempts,
  blobs, candidates and revisions from disappearing (S532 integrity: modified or deleted records should be detectable;
  here they cannot be deleted through the application at all).
- Limitations: a local user with file access can still edit the database; this is not tamper-proof storage.

## R4 Where in the chain

- Decision: directly inside the MG-180 audit layer, so both see the same request and response; the MG-485 attempt id
  is read from the persistent budget layer after `send`.

Sources: S532 (OWASP Logging Cheat Sheet).
