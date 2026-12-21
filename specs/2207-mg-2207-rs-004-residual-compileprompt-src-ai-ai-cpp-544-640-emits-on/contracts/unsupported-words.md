# Contract: unsupported prompt words (MG-2207)

## Core functions (mg_core, Qt-free)
- `unsupportedPromptWords(prompt)` -> ordered list of words (data-model.md); empty for an empty prompt.
- `unsupportedWordsNotice(prompt)` -> the notice text (data-model.md).

## Offline planning report
- `planWithFallback(nullptr, prompt, ...)` sets `report.unsupportedNote = unsupportedWordsNotice(prompt)`; the plan is
  unchanged. With a provider plan the field stays empty.

## CLI
- `midigenesis generate --prompt "<text>" --out <file>`: after the `prompt key:` and `prompt tempo:` lines, one line with
  the notice when it is not empty. Exit code, MIDI bytes and project bytes are unchanged.

## Test
- `backlog.cap_0566.ac01_name_unsupported_prompt_words`: `mg_core_tests prompt_key_check unsupported`, passes on
  `prompt_key_check: OK`. `prompt_key_check unsupported-planted` runs the same cases with the notice replaced by an
  empty one and must print failures (the test's self-check that the planted fault is caught).
