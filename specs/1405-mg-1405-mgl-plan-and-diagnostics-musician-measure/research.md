# Research: MG-1405 (AC-4)

- Today (MG-2603, src/ai/ai.cpp applyTempoWords): slow -> preset tempoMin, fast -> tempoMax, moderate -> tempoDefault;
  "upbeat" is in the fast list. Callers: CLI requestFrom and the two announcement blocks of cmdGenerate
  (src/cli/main.cpp), and the lab arm generateLikeCli (src/evolution/lab_commands.cpp), which replays recorded
  experiment prompts.
- Decision: route enum with the MG-2603 route as the explicit "earlier" value; the CLI passes Ranges; the lab arm passes
  Ranges only for `tempo_words: "ranges"` (ArmRequest field; the studio lab command that fills ArmRequest is another
  slot's file and is not changed, so its requests keep the earlier route). Rationale: owner rule "new songs only"
  (MG-1544, MG-3844): a missing field is the earlier route, no fallback.
- Decision: value = clamp(preset value, range) so the genre still shapes the tempo inside the range.
  Alternative: the range midpoint (rejected: ignores the genre).
- Decision: only "upbeat" becomes its own kind; "up-tempo"/"uptempo" stay fast (clarification 3).
- Decision: note text `prompt tempo: 70 BPM (tempo word "slow": the 60-80 BPM range, preset lofi_hiphop 60-84 BPM)`.
- Stored project requests carry the numeric tempo, so `reproduce`/replay paths are unchanged without any field.
