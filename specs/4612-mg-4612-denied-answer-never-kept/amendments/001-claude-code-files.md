# Amendment 001: a denied Claude Code answer is in no file (MG-4612)

Status: draft. Written 2026-12-25 on fix/t1-privacy (f1f5d8f866, fa401d4d11, 43f4febea7) after research ruling 281, never joined; taken over
by meaning onto newer code on 2026-12-29. Not built or run yet.

## Why

FR-001 to FR-003 cover the records of the provider chain. The Claude Code route also writes its own files. With the answer denied it still
wrote the raw stream (`replies/call-N.stream.jsonl`, MG-4067), so every word of the denied answer stayed in the data folder.

## Requirements

- **FR-012**: On the Claude Code route a denied answer (its response is marked as denied by isolation) MUST leave no reply file and no stream
  file, with transcripts on or off, and none of its words in any file, temporary files included. The call record MUST keep the code, the
  reason, the byte count, the SHA-256 and the tokens. The AI panel MUST still show the words, because the person paid for them. Every other
  started send that failed or was stopped (cut off, timed out, cancelled) MUST keep its files as today (MG-4067). The privacy guide MUST say so.
- **SC-005**: After a denied Claude Code answer that carries a planted phrase, 0 files under the data folder, the song's folder and the
  temporary folder hold the phrase, with transcripts on and off, and the call record holds its tokens; after a cut-off answer, the stream
  file still holds what arrived.

The SHA-256 is in the call record of the data folder only. FR-003 is unchanged: the audit row of the song still has no hash of a denied answer.

## The Claude API route is different (ruling 523)

FR-012 holds for the Claude Code route only. The Claude API route stores every paid answer before anything else is done with it (MG-5231),
also one that a check denied: its words are in `claude-api/projects/<song>/replies/api-call-N.txt`. Both rules stay. The song's records hold
no word of a denied answer on either route (FR-001 to FR-003). docs/guides/ai-composer.md names both.

## FR-008 was not met

FR-008 says that a request refused before it is sent keeps no transcript, in the chain or in the song. The code kept one with the request in
it, and the test allowed it; T006 was ticked all the same and is open again until the two tests of A004 have run green. The repair (bdb177088d, d8ecf7b93a) had not been joined either.

## Open

- FR-010 can't be tested as T016 describes: the command-line studio's mock and replay have no isolation layer, so no denied answer reaches
  `studio provider send`. Proposed for the lead: test that no file the command writes holds the held text of any failed reply.

## Tasks

- [ ] A001 A denied answer of the Claude Code route writes no reply and no stream file; its call record gets `denied_reply` (FR-012)
- [ ] A002 The AI panel shows the words of the denied answer and says that they are only in the window (FR-012)
- [ ] A003 Tests: `test_verb_reply_kept` cliDeniedAnswerIsInNoFile (three codes, transcripts on and off), cliCutOffStreamIsStillKept (SC-005)
- [ ] A004 A request refused before sending keeps no transcript: `test_response_isolation_chain` refusedBeforeSendingIsAFailedRecord,
  `test_mg4207_session_record` refusedBeforeSendKeepsNoSongTranscript (FR-008)
- [ ] A005 The studio's own song hook keeps no word of a denied answer: `test_mg4207_session_record` deniedAnswerKeepsNoSongText, five codes
  (closes T004 when it has run)
- [ ] A007 docs/guides/ai-composer.md names both routes (ruling 523)
- [ ] A006 docs/guides/privacy-security.md names what is kept of a denied answer (FR-012)
