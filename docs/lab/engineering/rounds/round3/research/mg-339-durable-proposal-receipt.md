# MG-339 Durable proposal receipt: research notes

Round 3 research note (one file per feature). New sources S554 and S555 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-11-30, read-only page fetches). Reused: S459 (atomic commit),
S553 (SQLite crash testing runs the operation in a child process), S551/S552 (limits). Claims are paraphrased. Nothing
was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S554 | Microsoft Learn, TerminateProcess | Remarks | Unconditional exit of all threads; the process cannot prevent it; asynchronous when used on another process. | An external kill at a printed marker reproduces the worst application crash without cleanup. | abort()/exceptions; random kills. | `test_workspace_crash` |
| S555 | Qt 6, QProcess | kill(), terminate(), waitForReadyRead() | kill() uses TerminateProcess on Windows; terminate() is only a polite request. | The test always uses kill(). | terminate(). | `test_workspace_crash` |
| S553 (reused) | How SQLite Is Tested | 3.3 Crash Testing | A child process runs the operation and the parent inspects the database afterwards. | Same structure at application level: the child records, the parent reopens and recovers. | In-process simulation only. | `test_workspace_crash` |

## Observed result (this host, 2026-11-30)

- Kill after the receipt commit: the reopened workspace lists exactly one pending proposal whose candidate id,
  candidate document hash and envelope hash equal the values the child printed before it was killed; the attempt is
  completed with unknown usage; integrity and foreign-key checks pass; recovery changes nothing.
- Kill after validation but before the commit: no candidate exists, the attempt is still dispatched; recovery marks it
  uncertain (task uncertain, one event) and a second recovery changes nothing; no request is sent by recovery.

## Limits

Process kill only (TerminateProcess). No power-cut, drive-cache or file-system ordering behaviour is exercised or
claimed (S551, S552). The child creates the workspace itself and uses a native/test provenance label; no provider was
contacted. Request intent and dispatch are MG-340; the user choice for uncertain requests is MG-341.
