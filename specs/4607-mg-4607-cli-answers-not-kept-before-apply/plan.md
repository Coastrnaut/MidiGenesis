# Implementation Plan: Claude Code answers are not kept before Apply

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Stop writing Claude Code answers and raw streams as plain files. With transcripts off the answer lives only in memory (the call record
keeps its hash), and the checked musical result is stored before display. With transcripts on the redacted answer goes only to the
encrypted MG-491 workspace store. Flip the tests that pin the old files; change the consent and window sentences after the owner's yes.

## Technical Context

**Language/Version**: C++20; Qt 6 in src/qt and src/gui; the MG-491 store is Qt-free (src/workspace)

**Primary Dependencies**: `keepExchangeTranscript` (include/midigenesis/workspace/transcripts.h:133) with the DPAPI cipher
(include/midigenesis/qt/transcript_cipher.h); the song's transcript setting (`TranscriptSettings.enabled`,
include/midigenesis/workspace/transcripts.h:41-44), which `keepExchangeTranscript` checks itself (reader T1R, 2026-12-24: not the
provider studio's `transcriptRetentionDays`, which belongs to the MG-179 files)

**Storage**: none new; files no longer written under `<data>/projects/<id>/replies/`

**Testing**: Qt Test offscreen with the stand-in Claude Code program (tests/gui/test_verb_reply_kept.cpp, test_ai_verbs_gui.cpp)

**Constraints**: no `claude` process; no network; no automatic resend; music never lost (Round 3 rule)

**Scale/Scope**: about 4 source files, 3-6 test files, 2 pages

## Where the change goes (read at the copy's commit)

- `src/qt/cli_studio_route.cpp:821-822`: drop the `keepNewCallFile(... ".txt" ...)` write of every complete answer; keep the hash in the
  call record (already `replySha`, :819).
- `src/qt/cli_studio_route.cpp:99-108` (`keepCliReplyAndStream`, MG-4067): no answer file and no stream file; the record keeps
  `reply_kept` as "memory" (in-window only) and the hash.
- `src/gui/cli_verb_transport.cpp:115-124`: `replyFile` stays empty; the panel's place sentence falls to its "only in this window" form
  (src/gui/ai_verb_panel.cpp:382-384).
- Transcripts on: after the call record is written, store the redacted answer with `keepExchangeTranscript` and the DPAPI cipher for the
  call's audit row; on failure, nothing is stored and the panel says so.
- Texts: consent sentence of MG-4398 (find its owner-approved string where the consent text is built) and
  src/gui/ai_new_song_window.cpp:44, both after the owner's yes (FR-007).
- Tests: tests/gui/test_verb_reply_kept.cpp:962-976 and the other tests that list `answers()` or `replies/` flip their expectation
  (FR-009); each is named in the commit message.

## Finding for the lead (not in this feature's scope)

- The studio's own transcript store (src/qt/transcripts.cpp, MG-179) writes JSON with no cipher ("Encryption is added by MG-180",
  include/midigenesis/qt/transcripts.h:5), while the summary says "encrypted raw transcripts" (privacy_summary.cpp:89). This plan uses
  the MG-491 store, which is encrypted. The mismatch of the MG-179 store and its sentence needs its own id.

## Constitution Check

- II Offline core: the MG-491 store is Qt-free; the cipher stays in mg_qtsupport. Pass.
- Studio 2.0 rules: musical results are stored before display; raw transcripts opt-in, encrypted, excluded from archives; no automatic
  resend. Pass.
- VII Privacy: repairs a broken promise; owner text gate on FR-007. Pass with the owner gate.

## Project Structure

```text
src/qt/cli_studio_route.cpp          # no answer or stream files; transcripts-on path
src/gui/cli_verb_transport.cpp       # replyFile empty
src/gui/ai_new_song_window.cpp       # window sentence (owner text)
tests/gui/test_verb_reply_kept.cpp   # expectations flip; new no-file test
```

## Complexity Tracking

Reverses MG-3588 FR-016, MG-4067 and the MG-4398 sentence (named in the spec for the owner).
