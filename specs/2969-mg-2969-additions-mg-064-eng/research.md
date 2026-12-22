# Research: MG-2969

## R1 Where conflicts come from
- Decision: print `ai::ConstraintSet::conflicts` of `ai::compilePrompt(prompt)` (Current grammars), unchanged texts.
- Rationale: MG-064 already produces them (several keys, several tempi, tempo unusual for the genre, calm mood with a fast tempo, tempo outside 40-200 BPM); `tests/core_standalone/prompt_key_check.cpp` asserts the several-keys case in core.
- Alternatives: new conflict wording (rejected: changes a passed contract for no gain).

## R2 Where the lines go
- Decision: right after the prompt preset line (MG-634), before the parts/length/unused lines and the `wrote` line.
- Rationale: existing multi-line regex tests (`cli.prompt_fields.all_fields`, `defaults_announced`) match key, tempo, metre, length and preset in sequence; none of their prompts has a conflict, so inserting nothing there keeps them; the new lines sit at the end of the prompt announcement block.
- Alternatives: after the key line (rejected: would split the key/tempo sequence that tests match).

## R3 Storage
- Decision: `promptConflicts` metadata entry = printed lines joined by `\n`, written only when non-empty.
- Rationale: matches `promptKey`/`promptTempo` (the printed line is stored); absent key keeps projects of conflict-free prompts byte-identical.

## R4 Existing coverage (residual check)
- First-key-wins and the widened grammar: core.prompt_key (prompt_key_check.cpp) already asserts them in core; this feature adds the CLI-level assertion (AC-1) through the two-key prompt.
- Tempo words: `cli.prompt_fields.tempo_*` assert printed lines; storage as promptTempo was not asserted (AC-3).
- T001 result (2026-12-21): git grep promptKey/promptTempo in tests: 0 hits; 'conflict: ' in tests/cli: 0 hits.
