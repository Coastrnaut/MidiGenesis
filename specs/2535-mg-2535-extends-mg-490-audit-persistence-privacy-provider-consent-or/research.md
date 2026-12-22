# Research: MG-2535 part 1

## R1. Where the report is built
- Decision: a mg_core read model over a `StoreReader` (`buildArchiveOpenReport`), plus text and JSON formatters.
- Rationale: the CLI restore path opens the new song through a `StoreOpener`; the studio import (MG-3814) can reuse it.
- Alternatives: computing it inside `importArchiveAsNewWorkspace` (rejected: changes the passed MG-354 import report and
  its callers; backups would need a second copy).

## R2. How the transcript policy is known
- Decision: the caller passes the policy: `excluded` when the backup manifest's `excluded` list names the transcript
  tables (the default for archives and backups), otherwise `carried`.
- Rationale: the opened song no longer has the transcript rows when they were scrubbed; only the manifest knows why.
- Alternatives: inferring from an empty transcript table (rejected: cannot tell "excluded" from "never recorded").

## R3. Whether a protected transcript can be opened here
- Decision: an optional `TranscriptCipher*`; with none, every stored transcript counts as "protected, cannot be opened
  here"; with one, a transcript that fails `TranscriptVault::open`-style decryption counts there too.
- Rationale: mg_core has no cipher of its own (DPAPI lives in mg_qtsupport); the CLI has no cipher, so the honest
  statement is "cannot be opened here".

## R4. What counts as lost music
- Decision: an audit row with `resultHash` set whose blob `blobs().contains(hash)` is false.
- Rationale: the MG-490 link requires the blob to be stored at link time; its absence after opening is exactly lost music.

## R5. Approval
- Decision: a row linked with a revision is approved; with only a candidate it is "candidate, no approval"; with neither,
  "no candidate or approval followed".
