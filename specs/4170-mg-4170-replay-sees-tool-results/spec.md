# Feature Specification: A replay notices a different tool result (MG-4170)

**Feature Branch**: `fix/recheck-rest-1`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Re-check of MG-180 (session audit and replay). A session audit fingerprints each request from the role and
text of its turns only. The tool calls an answer made and the tool results sent back are left out, and the turn that
carries tool results has no text. So a replay in which a tool returned something else still matches the recording and
serves the recorded answer instead of stopping, and two different requests can carry the same fingerprint.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: Does the version-2 fingerprint include the id of a tool call, which the provider chooses? → A: Yes. On a replay the ids come from the recorded answers, so they match; a different id means a different conversation.
- Q: Do the other users of the request fingerprint (provider-run manifests, album bible records, the batch fingerprint) move to version 2? → A: No. They keep version 1 so their recorded values stay comparable (FR-006); only the session audit and its replay use version 2.
- Q: Is a person warned when a version-1 record with tool results is replayed? → A: No separate warning; the record says version 1 and a divergence message names the version (FR-005). Re-recording gives version 2.
- Q: Does the divergence message say when only a tool call or tool result differs, for example a tool that returns a fresh id each run? → A: Yes (lead, 22 December, 21:00: "the message has to name that cause"). A version-2 record also keeps the version-1 fingerprint, so the replay can tell a difference in tool calls or results alone from one in the prompt or text, and the message names it (FR-008).

### Session 2026-12-23

After an independent reader's finding. Autonomous run: a reversible lead default, not an owner approval.

- Q: What does a replay say when an earlier answer of the recording was redacted? → A: That. The replay serves the
  redacted answer (MG-4171), so the request built from it holds the replaced text and differs from the recorded one even
  on an unchanged song. The message names the redaction as a cause and not a tool with new ids (FR-008).
- Q: Can such a session be replayed to its end? → A: No, when a later request holds the redacted answer: the private value
  is gone, so the recorded fingerprint can't be met, and serving an answer to a request that doesn't match is the fault this
  feature removes. Recordings with version-1 fingerprints still replay as before.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A replay stops when a tool returned something else (Priority: P1)

A person replays a recorded role session (`studio role run <role> --task ... --provider replay:<session audit>`) to
reproduce it without a model. If the song has changed since the recording, the role's tools read different music, so the
replay is no longer the recorded session. The person must be told that the replay diverged, not be handed the recorded
answers as if they still applied.

**Why this priority**: a replay that silently serves answers to a different conversation gives results that look
reproduced but are not. That is the fault.

**Independent Test**: record a role session with a scripted model whose first answer calls a song-reading tool. Replay
it on the same song: it succeeds. Change the song and replay again: the command exits 10 with
`studio.provider.replay_diverged`, and nothing is staged.

**Acceptance Scenarios**:

1. **Given** a recorded role session whose first answer called a song-reading tool and in which nothing was redacted, **When** the person replays it on the
   unchanged song, **Then** the recorded answers are served and the command succeeds.
2. **Given** the same recording, **When** the person replays it after a note of the song changed (so the tool result
   differs), **Then** the replay stops at the second request with `replay.diverged` (command code
   `studio.provider.replay_diverged`, exit 10), and no proposal is staged.
3. **Given** a recording, **When** a replayed request differs only in a tool call the model made (its id, name or
   input), **Then** the replay stops with `replay.diverged`.
4. **Given** a recording in which a tool call or an answer text was redacted, **When** the person replays it on the
   unchanged song, **Then** the replay stops at the first later request that holds the redacted part, and the message
   says that an earlier answer was redacted when the session was recorded, that this can happen on an unchanged song, and
   does not name a tool with new ids.

---

### User Story 2 - Recordings say which fingerprint they carry (Priority: P1)

A person or a reviewer opens a session audit and needs to know how its request fingerprints were made. New recordings
carry fingerprint version 2, which covers tool calls and tool results. Recordings made before this change carry
version 1 and stay readable and replayable as before.

**Why this priority**: AC-2. Old audits must not become unreadable, and nobody must mistake a version-1 match for a
check of tool results.

**Independent Test**: write an audit, read it back: each record says version 2. Read an audit written before this change
(no version field): each record says version 1, and its replay matches as it did before.

**Acceptance Scenarios**:

1. **Given** a new recording, **When** it is written, **Then** every record carries `request_hash_version` 2.
2. **Given** an audit file without `request_hash_version`, **When** it is read, **Then** each record reports version 1
   and a replay of a matching request serves the recorded answer, as before.
3. **Given** a replay that diverges, **When** the message is shown, **Then** it names the record and the fingerprint
   version that was compared.

---

### User Story 3 - Requests without tools behave as today (Priority: P2)

Replays of single requests without tools (`studio provider send --provider replay:...`) and every other user of the
version-1 fingerprint keep their results.

**Why this priority**: AC-3. Most recorded requests have no tools, and the fingerprint values in provider-run
manifests, album bible records and batch fingerprints are recorded identifiers.

**Independent Test**: for a request without tool calls or results, the version-2 fingerprint equals the version-1
value, and the existing provider replay checks pass unchanged.

**Acceptance Scenarios**:

1. **Given** a request without tool calls or tool results, **When** its fingerprint is computed in version 2, **Then** it
   equals the version-1 fingerprint.
2. **Given** the existing provider send replay with the same prompt, **When** it runs, **Then** the recorded answer is
   served; with another prompt it stops with `replay.diverged`, as before.

### Edge Cases

- A tool result with an error flag differs from the same text without it: the fingerprints differ.
- The opaque answer blocks of a turn (thinking blocks kept to send back unchanged) are never part of the fingerprint
  (unchanged rule of MG-1214).
- A version-1 record whose request had tool results is still compared in version 1, so a different tool result cannot
  be noticed for it. Its record says version 1, and the divergence message names the version.
- A record whose `request_hash_version` is not 1 or 2 is refused when the audit is read (`audit.format`), never compared
  with a guessed version.
- The audit format number stays 2, so older builds that read format 2 still open new files and ignore the new field.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The version-2 request fingerprint MUST cover, for every turn that has them, the tool calls (id, name,
  input) and the tool results (the call they answer, their content, their error flag), besides everything version 1
  covers; a turn without tool calls or results is fingerprinted exactly as in version 1.
- **FR-002**: For a request without tool calls or tool results, the version-2 fingerprint MUST equal the version-1
  fingerprint.
- **FR-003**: Every new audit record MUST store the fingerprint of version 2 and say so (`request_hash_version`: 2).
- **FR-004**: Reading an audit MUST accept records without `request_hash_version` as version 1 and refuse any other
  value than 1 or 2 with `audit.format`.
- **FR-005**: A replay MUST compare each request with the fingerprint of the record's own version and stop with
  `replay.diverged` on a difference; the message MUST name the record and the version.
- **FR-006**: The other users of the version-1 fingerprint (provider-run manifests, album bible records, the batch
  fingerprint, the workspace's provider audit rows) MUST keep their values.
- **FR-008**: A version-2 record MUST also store the version-1 fingerprint of its request (`request_hash_v1`). When a
  replay diverges and the version-1 fingerprints match, the message MUST say that only a tool call or tool result
  differs and that a tool returning a new id or revision on each run causes this; otherwise it MUST say that the prompt,
  text, model or offered tools differ. A record without `request_hash_v1` gets the second message. When the replay has
  already served an answer that was redacted at recording time, either message MUST say so in plain words, and that the
  request can differ even if the song is unchanged, in place of the cause of the new id or revision.
- **FR-007**: The recorded-fields guide MUST list `request_hash_version` and `request_hash_v1` with the other audit
  record fields. The
  fingerprint MUST stay a hash: without the transcript switch, a record holds no prompt, answer, tool input or tool
  result text.

### Key Entities

- **Request fingerprint**: a SHA-256 over the canonical form of a request. Version 1: model, output limit, system text,
  schema fingerprint (answer form and offered tools) and each turn's role and text; and, only when the request has them,
  the reasoning setting, the grammar's fingerprint and the mark that asks for a cached beginning. Version 2: version 1 plus each turn's tool calls and tool results,
  written only for turns that have them.
- **Audit record**: one provider call in a session audit; it gains the fingerprint version it was made with and, for
  version 2, the version-1 fingerprint beside it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A replay of a recorded role session after a change to the song stops with the divergence code in 100% of
  runs, and stages 0 proposals.
- **SC-002**: A replay of the same session on the unchanged song serves every recorded answer (0 divergences).
- **SC-003**: Audits written before the change (records without `request_hash_version`) are read with 0 errors, and
  each record reports version 1.
- **SC-004**: The test of SC-001 fails when the fingerprint is planted back to role and text only.
- **SC-005**: Fingerprints of requests without tools are unchanged (0 differences) for the existing checks.
- **SC-006**: In the replay of SC-001 the person reads, in the error message, that only a tool result differs and that
  a fresh id or revision causes this; a replay with another task names the prompt or text instead.
- **SC-007**: In 3 of 3 redacted recordings (a path and a name in a tool call, a value under a credential name in a tool
  call, a name in the answer text) the replay's message names the redaction and never the tool with new ids; a
  recording without redaction never mentions it.

## Assumptions

- Replays run only from recorded audits; nothing is sent to a provider and nothing costs money.
- The role run builds the same first request on replay as when recorded (same role, task, model label and tools);
  the replay on the unchanged song (SC-002) checks this.
- The audit file format number does not change; the new field is additive.
- Out of scope: writing, keeping and deleting session audits from the product (MG-4171) and redacting tool calls in a
  transcript (MG-4171 AC-3). This feature only changes how a request is fingerprinted, recorded and compared.
- Tool results that hold fresh identifiers (for example a staged proposal's revision id) differ between a recording and
  a later run; such replays now stop with `replay.diverged`, which is the intended reading of AC-1, and the message names that
  cause (FR-008).
