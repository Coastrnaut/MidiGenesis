# Data model: MG-5231

## Stored answer (file)

- Place: `<app data>/claude-api/projects/<song key>/replies/`.
- Name: `api-call-<n>.txt`; when taken, `api-call-<n>-<k>.txt` with the smallest free k from 2. Once used:
  `<same stem>.used.txt`.
- Bytes: the text that came back, exactly (UTF-8 as received); never rewritten.
- States: unused (offered at opening) → used (renamed); unused or used → gone (deleted by the person or with the song's AI
  exchanges). A failed rename stays unused.

## Closing line (`mg.studio_api_call/1`, event `close`)

- New optional field `answer_sha256`: lowercase hex SHA-256 of the stored bytes; absent when nothing was stored. Readers that
  don't know it ignore it (the reader already keeps unknown fields).

## SendOutcome (route result)

- `answerFile`: UTF-8 path of the stored file, "" when not stored.
- `answerStored`: true when the file holds all of `reply`.

## UnusedAnswer (reader result)

- `file`, `callId` (`api-call-<n>`), `text`, `problem` ("" or why it can't be read), newest first.
