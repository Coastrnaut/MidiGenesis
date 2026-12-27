# Implementation Plan: Studio critique keeps its send-rights record or refuses

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

In the `local:qwen` branch of `studio critique`, call `ai::sendrights::appendSongRecord` on the consent store's folder before the
rights-book grant and the send; return its failure as the command's refusal. Keep the standard-error line and provenance.

## Technical Context

**Language/Version**: C++20 (src/cli/studio, no Qt)

**Primary Dependencies**: src/cli/studio/studio_critique.cpp:215-229; `appendSongRecord` (include/midigenesis/ai/send_rights.h:115-116,
src/ai/consent/send_rights.cpp:148-153); `ws::resolveConsentStorePath` (include/midigenesis/workspace/consent_store.h:111, honours
`MIDIGENESIS_CONSENT_STORE`, :32)

**Storage**: one appended line in `<settings folder>/send-rights.jsonl` (the same file and line format the studio writes)

**Testing**: the existing check tests/cli/studio/critique/critique_local_ws_check.cpp (case 9, MG-4036) runs the binary with a
scratch consent store and a loopback stand-in; it gains the record and the refusal cases

**Constraints**: no new sentence a person sees without the owner (spec FR-005); the person's real settings folder is never used in tests

**Scale/Scope**: under 1 hour

## Design (read at the copy's commit)

- Folder: `ws::resolveConsentStorePath().parent_path()`; the command already resolves this path at :200 for the consent check.
- Order in the `material.imported()` and not-dry-run branch: build `at`; `appendSongRecord(folder, material, kLocalProvider, at)`; on
  failure return its error (code `send.rights_record_failed`, its existing message); then `songRecordLine` to standard error and to
  provenance, then `rightsBook().grant`, then the critic's material.
- Exit status: the command's existing mapping of consent refusals (case 9 expects exit 8 for `studio.consent.*`); the implementer
  confirms how `send.rights_record_failed` maps and records it in the converge table; the README sentence waits for the owner.
- MG-4617 may later change the folder rule; this code then reads the rule's function instead of the consent store's folder.

## Constitution Check

- Consent recorded before an outbound send; no silent continuation on a save failure (CLAUDE.md offline rules). Pass.
- Mocks never count as real models: loopback stand-in only. Pass.
- Qt-free: src/cli/studio and src/ai stay Qt-free. Pass.

## Project Structure

```text
src/cli/studio/studio_critique.cpp                         # the write before the grant
tests/cli/studio/critique/critique_local_ws_check.cpp      # record and refusal cases
docs/cli/README.md:3812-3814                               # only after the owner's yes
```

## Complexity Tracking

None.
