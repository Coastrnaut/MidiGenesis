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
Measured: lofi_hiphop band 60-84 BPM (slow = 60), pop 96-124 (upbeat = 124, mid-tempo = 112), techno 125-135
(fast = 135). "upbeat pop song in D minor at 3/4, 100 seconds" prints key, tempo, metre (3/4 stated), length (69 bars,
100.2 seconds) and preset lines in order. "in e-flat" reads Eb major; "in eb", "lost in a flat field", "a hit in a #1
spot" read no key. X1 census (no tempo word in its briefs) and cli.r6_studio_lab_commands (P-text equals generate) pass
unchanged. Targeted run after `git merge main`: 81/81 passed, governance.interface_index and governance.r6_test_honesty
included.
