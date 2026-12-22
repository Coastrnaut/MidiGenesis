# Research: MG-3385

- compilePrompt (src/ai/ai.cpp) reads a digit metre first, else the waltz word as 3/4 with meterText "waltz"; generate prints it as `prompt meter: 3/4 (stated "waltz")` (the AC-2 failing label). Decision: meterSource "inherited" for the genre word; line `prompt meter: 3/4 (inherited from the genre word "waltz")`.
- Lengths are read only as digits. Decision: number words one..twenty, thirty, forty, fifty, sixty, ninety before minute(s)/second(s) (space or hyphen), stored apart and taken only by readAsNewBrief, so a replayed brief is unchanged.
- generate --preset replaces the metre with the genre profile's and clears the sections (preset form), so "in 4/4" with --preset folk_waltz plays 3/4. Decision: keep the prompt's explicit metre; for an explicit prompt length set totalBars to the plan's bar count (MG-1395 stretching). Alternatives: keep the plan sections (rejected: the preset's own form labels would be lost).
- Sources line printed after every existing line, so `cli.prompt_fields.all_fields` (which ends at "wrote ") keeps passing.
- Goldens: grep tests/ for "waltz" metre and word lengths in golden prompts: none.
