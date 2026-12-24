# Feature Specification: Studio critique keeps its send-rights record or refuses

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4616 (T1 privacy / lost record; research R164; repair of passed MG-4036 under cycle-time rule 8). `studio critique` with
the local critic writes its send-rights line with an unchecked `fprintf` to standard error, then grants and sends anyway
(src/cli/studio/studio_critique.cpp:224-228). It must write the durable send-rights record before the send, and refuse with
`send.rights_record_failed` when the write fails. Acceptance: a planted fault that removes the write turns the test red.

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- For an imported song and `--send-rights-confirmed`, the command builds `songRecordLine`, prints it to standard error, grants the
  in-process rights book and sends (:219-229). Nothing is written to disk; a closed or full standard error loses the record silently.
- The line also goes into the critique's provenance as `send_rights` (:271).
- The durable writer exists: `appendSongRecord(dir, material, route, at)` appends one line to `dir/send-rights.jsonl` and fails with
  `send.rights_record_failed` and the message "the send confirmation could not be saved (...); nothing was sent"
  (src/ai/consent/send_rights.cpp:148-153, include/midigenesis/ai/send_rights.h:115-116). The studio window uses it
  (src/gui/context_action_dialog.cpp:418-420, src/gui/composer_session.cpp:525-527).
- The command line already finds the person's settings folder for consent (`ws::resolveConsentStorePath`, include/midigenesis/workspace/consent_store.h:111).
- docs/cli/README.md:3812-3814 says "with it the confirmation line goes to standard error and into the critique's provenance".

## Clarifications

### Session 2026-12-24

Lead decisions, reversible.

- Q: Which folder does the command write to? → A: The folder of the consent store (`resolveConsentStorePath().parent_path()`), so the
  record sits beside the consent the command already reads. That is the person's settings folder, or the folder of the file named by
  `MIDIGENESIS_CONSENT_STORE` (src/workspace/consent_store.cpp:248-252), which the tests set to a scratch folder. MG-4617 sets one folder rule for every writer and migrates old records;
  this feature takes whatever that rule gives once MG-4617 lands, and today uses the consent store's folder.
- Q: When is it written? → A: After the confirmation check and before the grant and the send; the grant and the send happen only when
  the write succeeded. A dry run writes nothing (as today).
- Q: What does the person see when it fails? → A: The existing message of `appendSongRecord` with code `send.rights_record_failed` and
  the exit status of the other consent refusals of this command; no new sentence is needed. If the implementer finds one is needed,
  it waits for the owner's yes.
- Q: Does the standard-error line stay? → A: Yes, unchanged, after the durable write; provenance `send_rights` stays too.
- Q: Which critique routes are in scope? → A: Only `--provider local:qwen` (the role critic on a loopback model), the one route that
  sends the song off the process; `--send-rights-confirmed` is refused on every other route (:163-165), and the mock and replay
  routes send nothing. A new sending route would come under MG-4618's route list.
- Q: Does the README change? → A: Yes. Proposed sentence, **WAITING FOR OWNER** (text a person reads): "with it the confirmation is
  saved in send-rights.jsonl in your settings folder before anything is sent, and also goes to standard error and into the critique's
  provenance; if it cannot be saved, nothing is sent (`send.rights_record_failed`)."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The record is kept before the send (Priority: P1)

**Why this priority**: the person's confirmation is the only proof the send was allowed; today it can be lost.

**Independent Test**: `studio critique --critic local` on an imported song with a scripted loopback stand-in (the host's test seam),
a temporary settings folder and `--send-rights-confirmed`.

**Acceptance Scenarios**:

1. **Given** an imported song and the confirmation, **When** the critique runs, **Then** send-rights.jsonl in the settings folder holds
   one new line for this song and route, written before the stand-in received the request.
2. **Given** a settings folder where the record cannot be appended (in the test, a directory named send-rights.jsonl), **When** the
   critique runs, **Then** it exits with `send.rights_record_failed`,
   the stand-in received nothing, and the rights book was not granted.
3. **Given** a dry run, **When** it runs, **Then** no line is written and nothing is sent (unchanged).
4. **Given** a song that was not imported, **When** it runs, **Then** no line is written (unchanged).

### Edge Cases

- Two runs in a row: two lines, never one overwritten.
- A standard error that is closed: the durable record still decides; the run is not refused for the standard-error line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The local critique of an imported song MUST append the send-rights record durably before the grant and the send.
- **FR-002**: A failed write MUST refuse with `send.rights_record_failed`; nothing is granted or sent.
- **FR-003**: Dry runs and songs that were not imported MUST stay as today.
- **FR-004**: The standard-error line and provenance `send_rights` MUST stay.
- **FR-005**: The README change MUST wait for the owner's yes (Clarifications).
- **FR-006**: A test MUST cover FR-001..FR-003 with a stand-in, never a real model; it checks the record exists at the moment the
  stand-in receives the request, not only after the run.
- **FR-007**: The record is the same `mg.send_rights/1` line the studio window writes (`songRecordLine`, send_rights.cpp:136-146:
  schema, origin, score hash, song key, statement version, route, time and any import mark), never song or answer text. The file name
  is the window's (send-rights.jsonl); its folder may differ from the window's (the window uses its app data folder,
  context_action_dialog.cpp:418) until MG-4617's one folder rule. Nothing sent to the local model changes, nothing is resent, and no other route or provider is used.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of confirmed local critiques of imported songs leave one record line before the send (today 0%).
- **SC-002**: 0 sends when the record cannot be written.
- **SC-003**: Each planted fault turns red exactly the case named for it in the FR-006 test
  (tests/cli/studio/critique/critique_local_ws_check.cpp) and no other test: the write removed, or moved after the send (the record
  case, which reads the file when the stand-in receives the connection, tasks T002); the write's failure ignored (the failed-write case,
  tasks T003). Each CTest log is kept outside the repository (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4616-<plant>.log).

## Assumptions

- The local stand-in is the existing host seam for `studio critique` tests; no live provider.
- Nothing of MG-1171..1183 is touched (B10.5). MG-4617 and MG-4618 are separate repairs of MG-4036.
