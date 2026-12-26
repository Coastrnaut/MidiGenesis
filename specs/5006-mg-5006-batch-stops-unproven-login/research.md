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
- **Known limit**: `cli.execution_error` on every song in a row is not stopped by `factory.repeated_error`, because it has no error key. As today; not changed here.

## A second code in the same output

- **Decision**: a session fault that the output shows counts before the code the call ended with.
- **Rationale**: the time limit, the end at a continued answer and the size limit report their own code and hide what the stream reader found (`ClaudeCodeCliProvider::send`), so such a song let the
  batch go on. The safety rule did the same.
