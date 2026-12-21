# Research: Prompt fields honoured or announced (MG-2603)

## R1 Where tempo words apply
- Decision: `generate --prompt` only (applyTempoWords called by the CLI), not inside compilePrompt.
- Rationale: compilePrompt feeds the brief compiler, analysis adherence, studio, lab and frozen evidence; changing it
  would change their outputs. The ask names the CLI generate output.
- Alternative: a new PromptTempoGrammar value; rejected as broader plumbing for the same effect.

## R2 Band values
- Decision: slow = tempoMin, fast = tempoMax, moderate = tempoDefault of the chosen preset; announced with the band.

## R3 Lowercase keys
- Decision: only with a joined accidental ('#', sign, "-flat", "-sharp") and the key context words; "in eb", "in a flat",
  "in g" stay unread (the "a"-article and "eb" ambiguities).

## Implementation notes
(Filled after the first run.)
