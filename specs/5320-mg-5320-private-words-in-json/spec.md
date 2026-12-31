# Feature Specification: Private words stay out of what is sent, also inside JSON (MG-5320)

**Feature Branch**: `feat/mg-5320-private-words-in-json`

**Created**: 2026-12-29

**Status**: Draft. Read by an outside reader at e5e82c5473 (B1 to B5, S1 to S4 put in since). The reader's yes: 2026-12-29, at 18bba5ad58.

**Input**: The lead's order of 2026-12-29: "a personal word at a line start inside JSON goes out unmasked"; kept small; every route that sends text is listed, with those that are not affected; tests for escapes before and after the word, for a real Windows path in JSON and for the critic's grammar answer; the preview must show what is really sent.

## What is wrong today

Before a text goes to a model, the program replaces private things in it: the Windows user name and the computer name ("personal words"), the names of tracks that aren't shared, file paths, e-mail addresses and keys. It looks at the text as it is written. Inside JSON a line break is written as the two characters `\n`. So in `"first line\nGreta sings"` the word before the check begins with the letter n, "nGreta" isn't "Greta", and the name goes out.

Measured on 2026-12-29 with the masking code of 2f787f2fe8 (20 kinds of value, 15 surroundings; lists in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5320-today.txt` and `mg-5320-today2.txt`):

| Kind | After `\n`, `\t`, `\r`, `\b`, `\f`, `\uXXXX` in JSON | Damage to the JSON |
|---|---|---|
| Personal word, name of a track that isn't shared | goes out | none |
| Path that begins with `/` or `~/` | goes out | a `\"` after the path loses its backslash |
| General `sk-` key that the program doesn't know | goes out | none |
| Windows path, network path, `file://` address | masked | a `\"` after the path loses its backslash |
| E-mail address | masked | the letter of the escape before it is lost |
| `api_key=...` | masked | a `\"` after the value loses its backslash |
| `api_key="..."` and `{"password": "..."}` in a text that the person pasted | go out, at every place in JSON, because the quote marks are written `\"` there | the first loses a quote mark |
| `Bearer`, `api_key =` and `"password" :` with a line break, a tab or a carriage return as the blank inside the form | go out at every place in JSON (`api_key=` with the break directly before the value is masked) | none, or one level of JSON inside JSON |
| A track's real name in an answer of the model that goes back to it (see the routes) | goes out | none |
| A run of more than 256 characters without a blank | masked | a `\"` after it loses its backslash |
| Listed or registered keys (all keys that the program itself uses), Claude, GitHub and AWS keys, `Bearer ...` | masked | none |

Second fault: a backslash inside a JSON text is written twice, so `"\"tab\\there\""` looks like the network path `\\there\`. The critic asks for MGL's grammar and gets an answer that is no JSON any more, for every user.

Plain text (not JSON) is masked rightly in all these cases, but for one: a path that begins with `/` or `~/` directly after a backslash or a control character goes out there too.

## Clarifications

### Session 2026-12-29

Answered by the writer with the recommended default (reversible; the outside reader may object).

- Q: Does the repair cover only personal words, or every private kind that goes out at the same place? → A: Every kind of the table. The cause is one and the same.
- Q: Does the revise panel's box show the sent text as one line, or laid out for reading? → A: Exactly the characters that are sent. The box is named "Exact text a provider would receive".
- Q: What happens to a request that was saved in the revise panel before this build? → A: It stays valid. Its stored fingerprint is taken before masking and doesn't change.
- Q: When it isn't clear whether a backslash belongs to an escape or to a path, what wins? → A: Privacy. More is replaced, never less.
- Q: May anything be masked less than today, so that a JSON text or the grammar stays whole? → A: No (the lead's ruling 521, after the outside reading). A repair of privacy masks nothing less, but for the glued values of FR-005 (ruling 522); when in doubt it masks one letter too many.
- Q: How does the program know that a text with two backslashes is the grammar's and no network path? → A: By a closed list read from the grammar itself, never by the look of the text.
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
7. **Given** track names not shared and an answer of the model with "lead 1" at the start of a line in JSON, into which the program put back the real name "Velvet Lead", **When** the answer is sent again, **Then** "Velvet Lead" is nowhere in the request and "lead 1" stands in its place.
8. **Given** `Bearer`, `api_key =` or `"password" :` with a line break, tab or carriage return inside the form, in JSON text, **When** the text is masked, **Then** the value is gone and the JSON can be read.

### User Story 2 - The model gets whole answers (Priority: P2)

The critic asks for the grammar of MGL and gets it as valid JSON, unchanged.

**Why this priority**: nothing private leaves, but the critic works with a broken grammar on every paid run that asks for it.

**Independent Test**: mask the answer of the grammar tool and compare it with the original.

**Acceptance Scenarios**:

1. **Given** a user name that isn't in the grammar, **When** the grammar answer is masked, **Then** it is the same, byte for byte.
2. **Given** a real network path `\\server\share\song.mid` in JSON text, **When** the text is masked, **Then** the path is replaced and the JSON can be read.
3. **Given** a line break of the person and then `\\nas01\"`, in JSON text, **When** the text is masked, **Then** the name of the server is gone, as today.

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
- A JSON value that ends with `api_key=`, also with an escaped line break, tab or carriage return after it: the text after it is replaced up to the next quote mark, so the JSON may be damaged. As today.
- `api_key='` whose quote mark is never closed: everything after it is replaced, up to the end of the text, and the JSON may be damaged. As today.
- `\\server\` in quotes, without a share: masked, as today, whatever stands before it. The person's own `tab\\there\"` is masked too.
- Only a part of a pattern or an example of the grammar, or an answer that was cut at its size limit within one: no longer the grammar's own text, so the network path rule holds, as today.
- A path that begins with `/` or `~/` directly after a backslash: masked, in plain text too. This is more than today.
- The private word itself begins with the letter of an escape: with the user name "Nina", `\nina` can be the name after a backslash or a line break and "ina". The name is taken, together with all backslashes directly before it, so the JSON can still be read at every depth. The same for every other value that begins with such a letter or with `/`, but for the name of a track and a secret from the list: there the backslashes stay and `n` is written before the replacement, `Greta\nova.mid` becomes `[personal]\npad 1.mid`, because the word before them must stay a word that the later rules know.
- An e-mail address after a backslash, `folder\nquint@example.com` or `folder\tim@example.com`: whether the first letter belongs to the escape or to the address can't be known. Both are taken, and `n` is always written in their place: `folder\n[email]`. So the JSON can be read, a line break stays one, and the result tells no letter of the address. The cost: a tab or another escape before an address becomes a line break.
- A text over the size limit is withheld as a whole and the request refused, as today.
- Broken JSON: the same rules, because the rules don't read the JSON; they only know what an escape is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An escape for a control character (`\n`, `\t`, `\r`, `\b`, `\f`, or `\u` with four hex digits, with one or more backslashes) ends the word before it and is not a part of the word after it. This holds for personal words, for names of tracks that aren't shared, and for the rule of MG-4717 that keeps the program's own names.
- **FR-002**: The same holds for the start of a path (`C:\`, `/home/...`, `/data/...`, `~/`) and of a key. A path that begins with `/` or `~/` is also taken directly after a backslash or any control character. Inside a form that allows blanks (`Bearer`, `api_key =`, `"password" :`) an escape for a line break, tab or carriage return is a blank.
- **FR-003**: A replacement never takes a part of an escape. A JSON text that could be read before masking can be read after it, at every depth, and everything outside the replaced values keeps its bytes. Four exceptions, each an edge case above: the first word after a path, an `api_key=` value or a long run directly before an escape goes with it; the backslashes directly before a value that begins with the letter of an escape or with `/` go with it, but before the name of a track or a secret from the list they stay and `n` is written after them; an escape directly before an e-mail address becomes a line break; after a JSON value that ends with `api_key=`, also with a break after it, the text is replaced up to the next quote mark, and after an `api_key='` whose quote mark is never closed up to the end of the text, and the JSON may be damaged.
- **FR-004**: A pattern or an example of a terminal of MGL's own grammar, read from the grammar, whole and written as in JSON with its quote marks, is no network path. Every other text that looks like one is replaced as today. The answer of the grammar tool reaches the critic without a change, unless it holds a personal word.
- **FR-005**: In plain text nothing that is masked today stays in the clear. In JSON the same, but for the grammar's own texts of FR-004, which hold nothing of the person. A backslash before a quote mark may stay where it was removed before. One exception, in plain text and in JSON (ruling 522): when several values are glued to one another without a blank between them, one of them may stay readable that was masked before. It happened in 3 of 700,000 random made-up texts without names of tracks, and in 81 of 700,000 with names of tracks and secrets from the list (measured on 31fcb60505). Closing these places damaged the JSON. The kinds are named in research.md R5.
- **FR-006**: A text without one of these places gets the same result as today, byte for byte, so fingerprints of old requests hold. Every expected value in a test that would change is named to the lead before the build, with its reason.
- **FR-007**: The repair is made in the one masking step that every route uses (table below). No route gets a rule of its own. An answer of the model that is sent again, with the real names of tracks put back in it, passes the step like every other text.
- **FR-008**: The revise panel's box shows the text after the masking step, with the same settings as a send, and gives size and fingerprint of that text. The fingerprint stored with a saved request, which guards that the request wasn't changed, stays as it is.
- **FR-009**: Masking a masked text again changes nothing.
- **FR-010**: What counts as private, the refusals (private marks, size, raw media) and the consent steps don't change. No new words for the person.
- **FR-011**: A quote mark written `\"` counts as a quote mark for the rules about `api_key="..."` and about fields such as `"password": "..."`, at every depth. The value goes. The quote marks of a field stay; `api_key="..."` is replaced as a whole, with its quote marks, as in plain text.

### Every route that sends text

All of them pass the one masking step, so all are repaired at once. "Affected" means that a line break of the person can stand inside JSON there today.

| Route | Form of the text | Affected today |
|---|---|---|
| AI action window: Regenerate, Vary, Revise a region (Claude API or local model) | JSON with the person's words, several lines allowed | **yes, a private word can go out** |
| Tool answers to the roles, `mgl_grammar` for the critic | JSON | **damaged, nothing goes out** |
| Tool answers to the roles, all others (`song.plan`, `song.sections`, ...) | JSON; `song.plan` has line breaks, but each line begins with a word of MGL; names have none | no |
| Answers of the model sent back to it by a role that uses tools (the Generate step of Compose, and every other session with roles): the text beside a tool call | the model's text, sometimes JSON; the song's real track names were put back in it | **yes, the real name of a track can go out** |
| Answers sent back for repair: windows of a full song with feedback | JSON, real track names put back | **yes, the same**; only the study program does this, the product composes full songs offline |
| Answers sent back for repair: song plan (repair, continuation), quick prompt, comparison study | MGL or JSON; no tracks of a song are attached, so no name was put back | no |
| Earlier tool calls sent back to the model | JSON values, each masked by itself | no |
| Revise panel with a provider | JSON with the person's request and note, several lines allowed | would be; the product has no sender for it, a send is refused |
| Full-song window requests | JSON of the program's words, bars and track words | no |
| Comments of the roles, form of the lead composer, specialist tasks | JSON of findings, numbers and names on one line | no |
| Bar difference request | JSON; constraints are masked before the JSON is written; not used by the product today | no |
| Context for a role (handoff preview) | JSON; a constraint with a path or a key is replaced before the JSON is written, a personal word isn't; the product only shows this text and doesn't send it | no |
| Compose, Ask, Section edit and the other AI verbs (Claude API and Claude Code) | plain text | no |
| Factory songs (Claude API, Claude Code, batches) | plain text | no |
| Song plan, long plan, pairwise judge | plain text | no |
| Album: bible and opinion | plain text with the bible as JSON; the bible allows no line breaks | no |
| Connection test, batch test, local studio commands | the program's own text, or plain text | no |

At the first sending the names of tracks that aren't shared are replaced on all these routes. Only the answer that comes back holds them again, because the program needs them.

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

- **SC-001**: All 20 kinds of value of the measurement and the three forms with a break inside (`Bearer`, `api_key =`, `"password" :`), in all 15 surroundings, in plain text, in JSON and in JSON inside JSON: 0 go out.
- **SC-002**: In the same cases the JSON can be read after masking, 100%, at both levels.
- **SC-003**: The grammar answer is unchanged for every role that may ask for it: 0 differing bytes, and the test `core.mg4717_own_names` reports 0 damaged answers.
- **SC-004**: A two-line request through the AI action window: 0 finds of the user name in the recorded bytes.
- **SC-005**: Box of the revise panel and recorded message text: equal in 100% of the planted cases.
- **SC-006**: The comparison with the old masking rules (`core.redaction_parity`) shows only differences that are listed with a reason; none of them masks less, except values glued to one another as in FR-005.
- **SC-007**: Masking the results of SC-001 again changes 0 bytes.
- **SC-008**: The tests of the refusals, of the private marks and of the consent steps pass without a change, and the list of the program's texts for the person holds no new one.
- **SC-009**: An answer with a track's real name put back at the start of a line in JSON, sent again: 0 finds of the real name in the recorded bytes.

## Assumptions

- Stacks on MG-4717 (2f787f2fe8): the own names of the program and of MGL stay. It joins after MG-4717.
- Chosen: the step learns what an escape is. Not chosen: reading the JSON and writing it again. That would miss JSON that stands between other text, and could move the fingerprints of old requests.
- The AI action window's missing text preview is a proposal for a new id, not a part of this repair, because it needs new words for the person.
- Provider calls in tests are stand-ins only. No live call, no key store.
- Requests that were sent before can't be called back; the repair works from its build on.
