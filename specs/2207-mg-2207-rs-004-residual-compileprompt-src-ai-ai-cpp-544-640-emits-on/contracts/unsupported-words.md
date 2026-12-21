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
  `prompt_key_check: OK`. The same run also checks every case against the planted fault (the notice replaced by an empty one) and fails
  unless the planted run reports each case that has words; `prompt_key_check unsupported-planted` runs only the planted
  side and exits 1.
