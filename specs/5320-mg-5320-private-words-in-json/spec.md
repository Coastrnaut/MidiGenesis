# Feature Specification: Private words stay out of what is sent, also inside JSON (MG-5320)

**Feature Branch**: `feat/mg-5320-private-words-in-json`

**Created**: 2026-12-29

**Status**: Draft. No code before an outside reader has read this spec (lead, 2026-12-29).

**Input**: The lead's order of 2026-12-29: "a personal word at a line start inside JSON goes out unmasked"; kept small; every route that sends text is listed, with those that are not affected; tests for escapes before and after the word, for a real Windows path in JSON and for the critic's grammar answer; the preview must show what is really sent.

## What is wrong today

Before a text goes to a model, the program replaces private things in it: the Windows user name and the computer name ("personal words"), the names of tracks that aren't shared, file paths, e-mail addresses and keys. It looks at the text as it is written. Inside JSON a line break is written as the two characters `\n`. So in `"first line\nGreta sings"` the word before the check begins with the letter n, "nGreta" isn't "Greta", and the name goes out.

Measured on 2026-12-29 with the masking code of 2f787f2fe8 (20 kinds of value, 15 surroundings; list in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5320-today.txt`):

| Kind | After `\n`, `\t`, `\r`, `\b`, `\f`, `\uXXXX` in JSON | Damage to the JSON |
|---|---|---|
| Personal word, name of a track that isn't shared | goes out | none |
| Path that begins with `/` or `~/` | goes out | a `\"` after the path loses its backslash |
| General `sk-` key that the program doesn't know | goes out | none |
| Windows path, network path, `file://` address | masked | a `\"` after the path loses its backslash |
| E-mail address | masked | the letter of the escape before it is lost |
| `api_key=...` | masked | a `\"` after the value loses its backslash |
| `api_key="..."` and `{"password": "..."}` in a text that the person pasted | go out, at every place in JSON, because the quote marks are written `\"` there | the first loses a quote mark |
| A run of more than 256 characters without a blank | masked | a `\"` after it loses its backslash |
| Listed or registered keys (all keys that the program itself uses), Claude, GitHub and AWS keys, `Bearer ...` | masked | none |

Second fault: a backslash inside a JSON text is written twice, so `"\"tab\\there\""` looks like the network path `\\there\`. The critic asks for MGL's grammar and gets an answer that is no JSON any more, for every user.

Plain text (not JSON) is masked rightly in all these cases.

## Clarifications

### Session 2026-12-29

Answered by the writer with the recommended default (reversible; the outside reader may object).

- Q: Does the repair cover only personal words, or every private kind that goes out at the same place? → A: Every kind of the table. The cause is one and the same.
- Q: Does the revise panel's box show the sent text as one line, or laid out for reading? → A: Exactly the characters that are sent. The box is named "Exact text a provider would receive".
- Q: What happens to a request that was saved in the revise panel before this build? → A: It stays valid. Its stored fingerprint is taken before masking and doesn't change.
- Q: When it isn't clear whether a backslash belongs to an escape or to a path, what wins? → A: Privacy. More is replaced, never less.
- Q: Does the AI action window get a text preview in this feature? → A: No, it needs new words for the person; proposed to the lead as a new id.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My name stays here, also at the start of a line (Priority: P1)

A person whose Windows user name is Greta selects bars, chooses Revise with AI and writes two lines, the second begins with "Greta". The text leaves with `[personal]` in place of the name.

**Why this priority**: a private word leaves the computer today although the program says that it is replaced.

**Independent Test**: send the request of the AI action window to a recording stand-in and search the recorded bytes for the name.

**Acceptance Scenarios**:

1. **Given** the user name "Greta" and the words "softer\nGreta likes it so", **When** the region is revised with AI, **Then** the request holds `[personal] likes it so` and "Greta" nowhere, in any case of letters.
2. **Given** a private kind of the table above directly after `\n`, `\t`, `\r`, `\b`, `\f` or a `\u` escape in JSON text, **When** the text is masked, **Then** the value is gone and the JSON can be read.
3. **Given** the same value directly before such an escape, before `\"` or after `\"` or `\\`, **When** the text is masked, **Then** the value is gone and the JSON can be read.
4. **Given** a track "Velvet Lead" and track names not shared, **When** the name stands at the start of a line in JSON text, **Then** the model gets the stand-in name ("lead 1").
5. **Given** the pasted text `{"password": "quiet-quint"}` in the words of the person, **When** the region is revised with AI, **Then** `quiet-quint` is nowhere in the request.
6. **Given** the path `C:\Users\Greta\song.mid` in a JSON text, at its start, after a line break and before a quote mark, **When** the text is masked, **Then** no part of the path is left except the characters around it.

### User Story 2 - The model gets whole answers (Priority: P2)

The critic asks for the grammar of MGL and gets it as valid JSON, unchanged.

**Why this priority**: nothing private leaves, but the critic works with a broken grammar on every paid run that asks for it.

**Independent Test**: mask the answer of the grammar tool and compare it with the original.

**Acceptance Scenarios**:

1. **Given** a user name that isn't in the grammar, **When** the grammar answer is masked, **Then** it is the same, byte for byte.
2. **Given** a real network path `\\server\share\song.mid` in JSON text, **When** the text is masked, **Then** the path is replaced and the JSON can be read.

### User Story 3 - The preview shows what is sent (Priority: P2)

The person opens the revise panel, writes a request with a name in it and reads the box "Exact text a provider would receive". It shows the text after the replacement, the same characters that a provider would get.

**Why this priority**: today this box shows the text before masking, so the person can't see that the name is replaced, or that it isn't.

**Independent Test**: compare the text of the box with the recorded message text of the same request.

**Acceptance Scenarios**:

1. **Given** the user name "Greta" and a request that holds it, **When** the box is shown, **Then** it shows `[personal]`, not "Greta", and the size and fingerprint are those of the shown text.
2. **Given** track names not shared, **When** the box is shown, **Then** it shows the stand-in names.
3. **Given** a request without anything private, **When** the box is shown, **Then** it shows the text of the request without any change.

### Edge Cases

- JSON inside JSON (`\\n`): the word is masked and both levels can still be read.
- A lone backslash and letter in plain text, `songs\nGreta`: the name is masked too. This is more than today and does no harm.
- A path, an `api_key=` value or a run of more than 256 characters followed directly by `\n`: a plain Windows path can hold `\n` as well (`C:\music\new`), so the first word after the break goes with it, up to the next blank. As today: nothing private leaves, a little of the person's text is lost to the model. Kept on purpose.
- `\\server\` in quotes, without a share: still masked. It is left alone only when a letter or digit stands directly before the two backslashes, as in `tab\\there`.
- The private word itself begins with the letter of an escape: with the user name "Nina", `\nina` can be the name after a backslash or a line break and "ina". The name is taken, together with the one backslash, so the JSON can still be read. The same for names of tracks.
- A single letter before an e-mail address in plain text, `folder\nquint@example.com`: the n is taken for an escape and stays; the rest of the address is masked.
- A text over the size limit is withheld as a whole and the request refused, as today.
- Broken JSON: the same rules, because the rules don't read the JSON; they only know what an escape is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An escape for a control character (`\n`, `\t`, `\r`, `\b`, `\f`, or `\u` with four hex digits, with one or more backslashes) ends the word before it and is not a part of the word after it. This holds for personal words, for names of tracks that aren't shared, and for the rule of MG-4717 that keeps the program's own names.
- **FR-002**: The same holds for the start of a path (`C:\`, `/home/...`, `/data/...`, `~/`) and of a key.
- **FR-003**: A replacement never takes a part of an escape. A JSON text that could be read before masking can be read after it, at every depth, and everything outside the replaced values keeps its bytes. The one exception is the edge case of a path, an `api_key=` value or a long run directly before an escape.
- **FR-004**: Two backslashes, a word, one or more backslashes and a quote mark, directly after a letter or digit, are no network path. The answer of the grammar tool reaches the critic without a change, unless it holds a personal word.
- **FR-005**: In plain text nothing that is masked today stays in the clear, with two exceptions: the single letter of the e-mail edge case, and the case of FR-004 (`tab\\there\"`, a word and no share). A backslash before a quote mark may stay where it was removed before.
- **FR-006**: A text without one of these places gets the same result as today, byte for byte, so fingerprints of old requests hold. Every expected value in a test that would change is named to the lead before the build, with its reason.
- **FR-007**: The repair is made in the one masking step that every route uses (table below). No route gets a rule of its own.
- **FR-008**: The revise panel's box shows the text after the masking step, with the same settings as a send, and gives size and fingerprint of that text. The fingerprint stored with a saved request, which guards that the request wasn't changed, stays as it is.
- **FR-009**: Masking a masked text again changes nothing.
- **FR-010**: What counts as private, the refusals (private marks, size, raw media) and the consent steps don't change. No new words for the person.
- **FR-011**: A quote mark written `\"` counts as a quote mark for the rules about `api_key="..."` and about fields such as `"password": "..."`, at every depth. The value goes, the quote marks stay.

### Every route that sends text

All of them pass the one masking step (`sanitizeRequest`), so all are repaired at once. "Affected" means that a line break of the person can stand inside JSON there today.

| Route | Form of the text | Affected today |
|---|---|---|
| AI action window: Regenerate, Vary, Revise a region (Claude API or local model) | JSON with the person's words, several lines allowed | **yes, a private word can go out** |
| Tool answers to the roles, `mgl_grammar` for the critic | JSON | **damaged, nothing goes out** |
| Tool answers to the roles, all others (`song.plan`, `song.sections`, ...) | JSON; `song.plan` has line breaks, but each line begins with a word of MGL; names have none | no |
| Earlier tool calls sent back to the model | JSON values, each masked by itself | no |
| Revise panel with a provider | JSON with the person's request and note, several lines allowed | would be; the product has no sender for it, a send is refused |
| Full-song window requests | JSON of the program's words, bars and track words | no |
| Comments of the roles, form of the lead composer, specialist tasks | JSON of findings, numbers and names on one line | no |
| Bar difference request | JSON; constraints are masked before the JSON is written; not used by the product today | no |
| Context for a role (handoff preview) | JSON; constraints are masked before the JSON is written | no |
| Compose, Ask, Section edit and the other AI verbs (Claude API and Claude Code) | plain text | no |
| Factory songs (Claude API, Claude Code, batches) | plain text | no |
| Song plan, long plan, repair of a plan, pairwise judge | plain text | no |
| Album: bible and opinion | plain text with the bible as JSON; the bible allows no line breaks | no |
| Connection test, batch test, local studio commands | the program's own text, or plain text | no |

What a program outside gets when it asks MidiGenesis through MCP isn't sent by MidiGenesis to a provider and isn't part of this feature.

### What a person can see

- AI action window: before the send it shows size and fingerprint of the request, not its text. So nobody could see there that the word went out. This feature doesn't change that window (see Assumptions).
- Request inspector and the preview of Claude Code: they show the text after the same masking step, so they showed the name unmasked, as it was sent. They are right again when the step is right.
- Revise panel: shows the text before masking. Repaired by FR-008.

### Key Entities

- **Personal word**: the Windows user name or the computer name, three characters or longer. The program finds them itself; there is no list for the person.
- **Escape**: a backslash and the character or characters after it, as JSON writes them.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 20 kinds of value in all 15 surroundings of the measurement, in JSON and in JSON inside JSON: 0 go out, apart from one case that is the same in plain text today and stays: a path beginning with `/` or `~/` directly after a backslash.
- **SC-002**: In the same cases the JSON can be read after masking, 100%, at both levels.
- **SC-003**: The grammar answer is unchanged for every role that may ask for it: 0 differing bytes, and the test `core.mg4717_own_names` reports 0 damaged answers.
- **SC-004**: A two-line request through the AI action window: 0 finds of the user name in the recorded bytes.
- **SC-005**: Box of the revise panel and recorded message text: equal in 100% of the planted cases.
- **SC-006**: The comparison with the old masking rules (`core.redaction_parity`) shows only differences that are listed with a reason; none of them masks less, apart from FR-005.

## Assumptions

- Stacks on MG-4717 (2f787f2fe8): the own names of the program and of MGL stay. It joins after MG-4717.
- Chosen: the step learns what an escape is. Not chosen: reading the JSON and writing it again. That would miss JSON that stands between other text, and could move the fingerprints of old requests.
- The AI action window's missing text preview is a proposal for a new id, not a part of this repair, because it needs new words for the person.
- Provider calls in tests are stand-ins only. No live call, no key store.
- Requests that were sent before can't be called back; the repair works from its build on.
