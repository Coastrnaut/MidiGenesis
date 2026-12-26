# Research: MG-4776

## What was confirmed in the code

- `readLines` skips every line that doesn't parse. `openCalls`, `nextCallNumber` and `resendRefusal` use it. `openCallsOf` (MG-4716) counts such lines but doesn't say which or what they mean.
- The appends write at the end of the file, so a record after a cut-off line is joined to it.
- `ApiVerbRoute::resend` and `openCalls` have no product caller (search of `src` on 2026-12-25). `openCallsOf` is called by `MainWindow::showOpenApiCalls`.
- The cost limit lock was let go after the reservation and before the open line. Two windows could therefore choose the same number.

## Decisions

### Which damaged lines stop a resend

- **Decision**: those after the call's open line; all of them when no line of the call is found.
- **Rationale**: lines are only added at the end, and a call's closing and resend lines always follow its open line.
- **Alternatives considered**: any damaged line of the song. Rejected: an old damaged line would block every later resend for good, without a reason.

### What counts as damaged

- **Decision**: every line that isn't a record of this schema with one of the three known events and a call number.
- **Rationale**: a line that parses but is something else may be a damaged record too, and nobody can tell.
- **Alternatives considered**: only lines that don't parse. Rejected: it would keep a silent gap.

### Number of a damaged line

- **Decision**: a number that is still visible in the text is respected, at most 15 digits.
- **Rationale**: it costs nothing and avoids two requests with one number. A cut number (4 of 41) is lower than the real one; the reader never pairs a damaged line with a request, so this does no harm.
- **Alternatives considered**: count each damaged line as one number. Rejected: it guesses.

### The cost limit lock

- **Decision**: hold it until the open line is written, at most 10 seconds longer when the record is in use elsewhere.
- **Rationale**: number and open line then belong together. The provider call stays outside.
- **Alternatives considered**: choose the number inside the append. Rejected: the reservation already names the number and is written first.
