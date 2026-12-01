# Implementation Plan: MG-355 Portable transcript option

**Branch**: `worktree-agent-a603427acd7d46769` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`exportArchive` (MG-353) accepts `ArchiveTranscripts::KeepProtected`: the MG-347 backup is created with
`includeTranscripts = true` (rows and settings untouched, ciphertext only) and the manifest records `protected`;
`Excluded` stays the default and the only policy of the studio action. `ArchiveRequest` has no cipher member and no
code path in `archive.cpp` touches `TranscriptCipher`; behaviour tests show archive bytes never contain the plaintext. Import is unchanged (MG-354); the imported song opens with
`WorkspaceService::open` and reads every version without any cipher; `TranscriptVault::open` with a different
test-only key is refused, with the right key on the same "machine" it opens (shows the ciphertext is intact). The
deferred portable encryption design lives in `docs/round3/research/mg-355-portable-transcripts.md`.

## Technical Context

**Language/Version**: C++20 (mg_core only; no Qt change)
**Primary Dependencies**: MG-353 `exportArchive`, MG-354 import, MG-491 `TranscriptVault`
**Testing**: `core.workspace_archive_standalone` updated (KeepProtected no longer refused); new
`test_workspace_portable_transcripts` (Qt, real SQLite): default export has no transcript rows/settings and no
ciphertext/plaintext bytes; imported song opens and reads every version and the candidate-free history without a cipher;
`protected` export keeps ciphertext byte-identical (compared row by row), no plaintext in the archive, metadata listed
after import, opening with a different key refused (`ws.transcript.decrypt` or `ws.transcript.integrity`), opening with
the original key on the import side succeeds (ciphertext intact); MG-353 Qt refusal row for KeepProtected removed
**Constraints**: no new UI; no plaintext path

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free, offline core | Pass |
| V Test-first | Pass |
| VI Honest evidence | Pass: a test-only cipher stands in for DPAPI; cross-machine DPAPI not claimed |
| VII Privacy | Pass: default excluded; protected keeps ciphertext only; no plaintext downgrade |

Post-design re-check: pass.

## Interfaces

See [contracts/portable-transcripts.md](contracts/portable-transcripts.md).

## Project Structure

```text
src/workspace/archive.cpp                                  (KeepProtected accepted)
include/midigenesis/workspace/archive.h                    (comments)
tests/core_standalone/workspace_archive_check.cpp          (expectation updated)
tests/workspace_qt/test_workspace_archive.cpp              (refusal row removed)
tests/workspace_qt/test_workspace_portable_transcripts.cpp (new)
docs/round3/research/mg-355-portable-transcripts.md        (deferred design; sources S454 reused, S774 new)
```
