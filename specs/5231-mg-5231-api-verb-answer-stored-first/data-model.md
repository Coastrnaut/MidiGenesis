# Data model: MG-5231

## Stored answer (file)

- Place: `<app data>/claude-api/projects/<song key>/replies/`.
- Name: `api-call-<n>.txt`; when taken, `api-call-<n>-<k>.txt` with the smallest free k from 2. Once used:
  `<same stem>.used.txt`.
- Bytes: the text that came back, exactly (UTF-8 as received); never rewritten.
- States: unused (offered at opening) → used (renamed when applied or kept, or once shown when it is an answer to Ask, a declined
  one, or a refused or cut-off one that was brought back); unused or used → gone (deleted by the person or with the song's AI
  exchanges). A failed rename stays unused.

## Answer line (`mg.studio_api_call/1`, event `answer`)

- Fields: `call` (number), `id` (`api-call-<n>`), `state` (`whole` | `cut_off` | `refused`), `stored` (bool), `sha256`
  (lowercase hex of the bytes that came back), `bytes` (count), `at`. Never the text or a path.
- Written once per call that brought back text, after the file (or its failed write) and before the closing line; none for a
  call without text.
- Readers: the record reader keeps it (known kind since MG-4803's reservation); the keyed resend check counts it as arrived and
  refuses; the open-calls notice still waits for the closing line. MG-4803 and MG-4666 read it later.

## SendOutcome (route result)

- `answerFile`: UTF-8 path of the stored file, "" when not stored.
- `answerStored`: true when the file holds all of `reply`.

## UnusedAnswer (reader result)

- `file`, `callId` (`api-call-<n>`), `text`, `problem` ("" or why it can't be read), newest first.
