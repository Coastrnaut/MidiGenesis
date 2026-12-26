# Research: MG-5006

Read in the code at e2a78bdcda; nothing was run.

## Which codes reach the last line today

- **Decision**: list the failures of one song; stop on the rest.
- **Rationale**: the last line of `classify()` lets the batch go on for every code that nobody thought of. Besides the two codes of ruling 360 these are `cli.model_swap`, `cli.start_failed`,
  `cli.cwd_in_repo`, `cli.flag_forbidden`, `cli.api_key_env`, `cli.bare_refused`, `cli.effort_invalid`, `cli.model_invalid`, `cli.unsupported_request`, `cli.max_budget`, `cli.cancelled`, `consent.required` and
  `factory.transmit_mismatch`. The next song would meet each of them again, or the program can't know.
- **Alternatives considered**: a list of codes that stop. It would miss the next new code, which is the fault at hand.

## Codes that go on

- **Decision**: `cli.error_result` and `cli.execution_error` (MG-4047: a new wording never fails a whole plan), `cli.max_turns`, `cli.continued`, `cli.output_too_large`, `cli.prompt_too_long`; by kind:
  refusal, malformed, timeout.
- **Rationale**: each says something about this song's text or answer.
- `cli.execution_error` and `cli.uncertain` (no result, no output) get an error key, so that the second in a row stops the batch. `cli.uncertain` for an error class that the reader does not know becomes `cli.unknown_error` in the runner and stops at once.

## A second code in the same output

- **Decision**: a session fault that the output shows counts before the code the call ended with.
- **Rationale**: the time limit, the end at a continued answer and the size limit report their own code and hide what the stream reader found (`ClaudeCodeCliProvider::send`), so such a song let the
  batch go on. The safety rule did the same.

## A line that is not JSON

- **Decision**: the reader judges the other lines first. `cli.malformed` replaces only a good answer or a milder ending (`cli.uncertain` without an unknown class, `cli.error_result`, `cli.execution_error`, `cli.max_turns`, `cli.empty_reply`).
- **Rationale**: it was returned before the checks of login, session and model, so one stray line of a plugin hid that the plugin was there. An output over 64 MiB was not read at all; now its first 64 MiB are.
- **Alternatives considered**: deciding in the runner from the recorded facts. Single sends use the same reader and would have kept the fault.

## When the stop counts

- **Decision**: right after the failure is sorted, as MG-4562 does for an unsaved reply. The message is written after the record.
- **Rationale**: the usage reading after a song can take seconds, and a free job started another paid song meanwhile.
