# Research: A credential in a tool result is hidden like one in a tool call (MG-4297)

Read on 2026-12-23 at base 02ccc5a8ff. Nothing was run; every fault is "read, not reproduced". Task T001 reproduces them first.

## 1. Two rules today

| | Tool call (`redactJson`, `src/ai/consent/privacy.cpp:346`) | Everything else (`jsonCredentials`, `src/ai/secret_scan.cpp:201`) |
|---|---|---|
| Names | compared without case, `_`, `-` (`:334`) | without case; with a fixed place for `_` or `-` (`:183`) |
| Values | every kind but null | only texts in quotation marks (`:213`) |
| Inside a text | yes, each text is searched after its marks are removed | no: `\"password\"` isn't recognised as a name |
| Cut text | not possible | text without an end is hidden to the end (second stage) |

- **Decision**: one list of names, used by both. The search in text takes over the other three points in its second stage. `redactJson` stays as it
  is.
- **Rationale**: the search in text runs at all places that FR-001, FR-003 and FR-005 name, through `redactText`: sending (`sanitizeRequest`),
  transcripts in the song (`keptTranscript`), transcripts in the data folder (`src/qt/transcripts.cpp:85`), audit files. No place can be forgotten.
- **Alternative considered**: read the tool answer as JSON and give it to `redactJson`. It fails for a shortened answer
  (`src/ai/provider/toolloop.cpp`, `clipUtf8` at 16,000 bytes) and for an AI answer with words around the JSON. It would also write unchanged answers
  anew, with other bytes.

## 2. The first stage stays

The first stage has to give the same output as the retired patterns; `core.redaction_parity` compares the two. The new forms go into the second stage,
as MG-1031 did with its own.

## 3. Fields inside a text

- **Decision**: the search recognises a name whose quotation marks have marks before them (`\"`, `\\\"`), and ends the value at a quotation mark with
  the same number of marks. The replacement carries the same marks, so the JSON around it stays valid.
- Up to 3 levels deep. Deeper ones are no real case; the guide says that the search can miss unusual forms.

## 4. Values that aren't texts

- **Decision**: after the colon, a value that starts with a digit, a minus or a letter ends before the next comma, bracket or white space; `null`
  stays. A list or an object ends at its closing bracket, brackets inside texts not counted. Without an end: to the end of the text.
- `{"secret": "[secret]"}` stays, so doing it twice changes nothing. The vault for transcripts relies on that (`src/workspace/transcripts.cpp:21`).

## 5. The record of a running task

`runDurableToolLoop` writes the tool's answer into the song before the next request (`src/workspace/durable_tool_loop.cpp:447`). It is raw today.

- **Decision**: hide only the credential fields before writing, and give the same text to the loop. Paths and addresses stay as today: the record lies
  in the song, which holds them as well.
- The mark of a request (`loopRequestDigest`) is made from the text in memory. An older record is used as it is, so its mark still fits; it is hidden
  when it is sent.
- The comparison with a repeated tool (`savedToolResult`, `opts_.recompute`) hides both sides first. Otherwise each hidden answer would count as
  different.

## 6. Musical fields

None of the 14 names is a field of a musical tool's answer. T011 compares all tools' answers for the songs of the tests before and after. `token`
isn't in the list (MG-660).
