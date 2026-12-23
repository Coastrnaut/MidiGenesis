# Feature Specification: A credential in a tool result is hidden like one in a tool call (MG-4297)

**Feature Branch**: `spec/next-consent`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4297 (privacy). What a tool reads from the song, and what the AI answers, get a weaker search for passwords than what the AI hands to a
tool. Acceptance as in the ledger, AC-1 to AC-3.

**The gap today** (read in this version, not reproduced):

1. What the AI hands to a tool goes through `redactJson`: any value under a name such as `password` or `accessToken` becomes `[secret]`
   (`src/ai/consent/privacy.cpp:346`, used at `:396`). The answer of a tool gets only the search in plain text (`:398`), and so do the AI's own
   answers and what is kept of all of them (`src/ai/consent/audit.cpp:63`, `:460`, `:461`).
2. The search in plain text knows `access_token` but not `accessToken` (`src/ai/secret_scan.cpp:183-195`), and it hides only values in quotation marks
   (`:213`). `"password": 482913` stays readable.
3. It also misses a field inside a text inside the answer. A comment of the song such as `{"password":"abc"}` stands in the tool's answer as
   `"{\"password\":\"abc\"}"`. The marks before the quotation marks keep the search from recognising the name (`decodeName`, `:140-180`). This is the
   way in which a credential really comes into a tool's answer: somebody pasted it into the song.
4. For the same reason a tool's answer stands unhidden in the record that a task keeps for going on after a restart
   (`src/workspace/durable_tool_loop.cpp:447`).

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Which names count? → A: The list that tool calls already use, in any case, with or without `_` and `-`. No name is added. A field `token` stays,
  because it is a revision number of the program (FR-002).
- Q: What about an answer that was shortened, and is no complete JSON any more? → A: The same rule. If the hidden value has no end, everything from
  its start is hidden (FR-004).
- Q: Does the rule also apply to instructions, messages and names? → A: Yes. There is one search in text for all, and two different ones would be the
  fault of today again (FR-005). A text without such a field stays as it is, byte for byte (FR-006).
- Q: Does the record for going on after a restart count as "kept"? → A: Yes. New answers are hidden before they are written there (FR-003). Older ones
  stay as they are and are hidden when they are sent (FR-008).
- Q: Are older transcripts rewritten? → A: No (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A pasted password does not go to the AI (Priority: P1)

A person has a song into which a line with a password or an access token was pasted, as a comment or a name. They let the Composer's roles work on it
with musical tools. A role reads the song. The provider gets the music, but not the password.

**Why this priority**: what was sent can't be called back.

**Independent Test**: open such a song, start a role with tools and a scripted provider that keeps what it receives; search in it for the planted
values.

**Acceptance Scenarios**:

1. **Given** a song whose comment holds a field `accessToken` with a text, **When** a role reads it with a tool, **Then** the provider gets `[secret]`
   in its place.
2. **Given** a field `password` with a number, **Then** the same holds.
3. **Given** the same field directly in the tool's answer, inside a text of it, or in an answer that was shortened, **Then** the same holds.
4. **Given** the AI repeats such a field in its answer, **When** that answer goes along with the next request, **Then** it is hidden there.

---

### User Story 2 - It is not kept either (Priority: P1)

With transcripts switched on, the person opens **Tools > Transcripts** and finds the exchange without the value.

**Why this priority**: a kept value can come out later, with a backup or a shared folder.

**Independent Test**: after story 1, search the opened transcript and the files of the song for the planted values.

**Acceptance Scenarios**:

1. **Given** transcripts are on, **When** the person opens the exchange, **Then** request, tool answer and AI answer show `[secret]`.
2. **Given** a task that was interrupted and goes on after a restart, **Then** its record holds no planted value, and the task goes on without asking
   the tool again.
3. **Given** a transcript or a task record from before this version, **When** it is opened or goes on, **Then** it can be read as before.

---

### User Story 3 - The music stays whole (Priority: P1)

Notes, chords, names, numbers and revision numbers reach the AI unchanged.

**Why this priority**: a role that gets a damaged song works badly.

**Independent Test**: compare the answers of all musical tools for a song without credentials before and after the filter.

**Acceptance Scenarios**:

1. **Given** a song without such a field, **When** any musical tool answers, **Then** the answer is sent byte for byte as before this feature.
2. **Given** a comment "the secret chord" or a section named "Password", **Then** it stays: only a value behind such a field name is hidden.

### Edge Cases

- The value is a list or an object: hidden as a whole.
- The value is `null`: stays. It holds nothing.
- The value is already `[secret]`: stays; hiding twice changes nothing.
- Two fields of the same name: both are hidden.
- The text is too long to be searched: withheld as a whole, as today, and the request isn't sent (MG-4314).
- The answer of a provider holds its own marked blocks beside the text: when the text was changed, the blocks of the text are built anew, as today for
  a changed path.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In the answer of a tool and in an answer of the AI, every value under a credential name MUST be replaced by `[secret]` before it is
  sent, whatever its kind (text, number, yes/no, list, object), at every depth, and also inside a text of the answer.
- **FR-002**: The names MUST be those of the rule for tool calls: one list for both.
- **FR-003**: The same MUST hold before anything is kept: transcripts in the song, transcripts in the data folder, audit files with text, and the
  record with which a task goes on after a restart.
- **FR-004**: The rule MUST also work when the text around the field is no complete JSON. A value without an end MUST be hidden up to the end of the
  text.
- **FR-005**: Instructions, messages, names and descriptions of tools MUST get the same rule.
- **FR-006**: A text without a value under such a name MUST stay as it was before this feature, byte for byte.
- **FR-007**: The count of hidden secrets that the window shows MUST include these values. The remark that a replay serves a changed answer MUST be
  set when an answer was changed by this rule.
- **FR-008**: Records that were kept before MUST stay readable and unchanged. A task that goes on from an older record MUST send its answers hidden.
- **FR-009**: The pages about privacy MUST say what is hidden in tool answers and that the search can miss unusual forms.
- **FR-010**: The tests MUST contact no provider and use only made-up values.

### Key Entities

- **Credential name**: one of the names of the list, compared without case, `_` and `-`.
- **Tool answer**: what a musical tool gives to the AI.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of 24 planted values (8 forms: other spelling, number, yes/no, list, object, inside a text, shortened, twice; each in a tool answer,
  an AI answer and a message) reach the scripted provider.
- **SC-002**: 0 of the same values are in the transcript the person opens, in the song's files or in the data folder.
- **SC-003**: For a song without credentials 100 % of the musical tools' answers are the same bytes as before.
- **SC-004**: 1 of 1 older transcript and 1 of 1 older task record can still be opened and continued.

## Assumptions

- This covers what the program sends to an AI and what it keeps. An assistant that is connected over MCP gets its answers on another way: MG-4328
  (names and chart text), MG-4322 (`song.read`).
- What the AI hands to a tool is already right (MG-4171) and stays.
- An approved plan with exact bytes (MG-4316 and the factory batches) goes on unless one of its texts holds such a field. Then the bytes differ, and
  it is refused as for any difference.
- Which public page names this behaviour: `docs/guides/privacy-security.md` ("Masked and redacted" under Credentials, and the part on what each way
  sends) and `docs/guides/ai-composer.md` ("Transcripts and replay"). Both change by a sentence (FR-009).
- For the owner: nothing.
