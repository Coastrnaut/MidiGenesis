# Research: MG-4207

## R1 Where to bind the record
- Decision: in `MainWindow::applySpendSafety`, which both studio chains already call (mainwindow.cpp:557,
  ai_connection.cpp:304) and which already binds the song's spend record with an open-on-use port.
- Alternatives: each caller (two places to keep in step; rejected).

## R2 Which text is kept
- Decision: the MG-4171 kept transcript (request lines with tool calls and results; answer text with tool call lines),
  redacted with the chain's privacy policy. The vault re-checks with the default policy (transcripts.cpp:21); the chain
  policy includes the default patterns, so redacting again changes nothing.
- Note: personal names are redacted only when the person's privacy settings name them (defaultPrivacyPolicy has none);
  tests plant a path and an e-mail address.

## R3 Which store for the transcript list
- Decision: open-on-use port over the song's database (one connection per call, as the budget port). Read-only songs
  open the database read-only and the dialog is read-only.
- Alternatives: the writer queue port (QueuedTranscriptPort) needs the document's writer, which is null for some songs.

## R4 Accepted score
- Decision: after `aiChangeDecided(true)` (both approval paths of composer_session.cpp), read the active branch head
  (`WorkspaceService::snapshot`) and link its `scoreHash` and revision id to the exchange the approved change carries
  (`ProposalAuthor::exchange`). Superseded alternative: the session's newest unlinked row (it could tie an offline
  change to a paid exchange it did not come from; lead decision 2026-12-22).
- Risk: `ProviderAuditLog::link` requires the result hash to be a stored blob; the head score is stored by its hash
  (MG-327 revision content). The studio test asserts the link.

## R5 Cipher per platform
- Decision: `qt::makePlatformTranscriptCipher()`; elsewhere than Windows nothing is kept and the list says so.

## R6 Leaving the records out of an archive
- Decision: a separate named exclusion, applied to the copy, on unless protected transcripts are kept.
- Rejected: adding `provider_audit` to `workspaceExportExclusions()`. The report after opening an archive reads that list
  to decide whether transcripts were left out; every archive made earlier would then count as one that carries them.
- The build events (MG-2609) name a record by its number, so they leave with it.

## R7 Deleting the records
- Decision: all of a song's records at once, transcripts first, in one transaction.
- Rejected: single records. `midigenesis_ws validate` recomputes the hash chain (MG-1718); a gap reads as "broken", and
  writing the chain again would make the check worthless. An empty table is "empty", and the next record starts a chain.
- Risk: SQLite numbers an empty table from 1 again (no AUTOINCREMENT), and a change that still waits carries its
  exchange's number. The last number is therefore kept, and the next record gets the one after it.
