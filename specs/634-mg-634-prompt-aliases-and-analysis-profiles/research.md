# Research: MG-634 Prompt aliases and analysis profiles

## Evidence (read-only, research lead)

- docs/lab/engineering-plan.md EP-13: "Same output for lofi, boom bap, pop; only 10 weight profiles".
- docs/lab/ai-songwriting-agenda.md F1 (three prompts, same 7-track 160-bar output; "boom bap" does not match the
  `boom_bap` preset), F2 (analyze defaults to progressive_trance; `--weights downtempo` prints no composite), upgrade
  candidates 1 and 2 (alias table, `--explain`, announced fallback; profile from project by default).
- docs/lab/paper/handoff.md section 5 item 1 (branch research/paper): 18 of 24 prose briefs naming a genre silently
  became progressive_trance; accept criterion: 0 silent fallbacks, notice names requested and used preset.
  Limitation: that run predates MG-635, so several requested genres had no preset at all; this feature's announcement
  names the words not recognised only generically (it cannot know which unknown word was meant as a genre).

## Current implementation (inspected)

- `src/ai/ai.cpp` `compilePrompt`: 17 hard-coded substring pairs; earliest position wins; unmatched -> genre unset;
  `planFromConstraints` then uses `progressive_trance` without a note. Substring matching means "pop" would match
  "popular"; "rock" maps to progressive_rock.
- Callers of `compilePrompt`: CLI generate (via planWithFallback), shell simpleRequest (studio simple flow),
  orchestration lead composer, comparative benchmark, GUI panels.
- `src/analysis/analysis.cpp` `genreWeightProfiles`: 15 authored profiles (10 historical + 5 MG-635).
  `weightProfileFor` fails for the other 42 presets; callers (CLI analyze, campaigns, package export, GUI panels)
  then print no composite, reject the job, or use an empty profile.

## Decisions

- **R1 Resolver location**: `mg::gen::resolvePromptPreset` in generators (next to `genreProfiles()`), so the table is
  built from the live catalogue and every preset is reachable by id and name automatically. Alternative (keep in ai):
  rejected, the CLI `aliases` command and tests need it without the ai planner.
- **R2 Normalisation**: ASCII lowercase; `&` becomes `n` ("r&b" -> "rnb", "drum & bass" -> "drum n bass");
  every other non-alphanumeric byte is a separator; words are runs of `[a-z0-9]`; non-ASCII bytes are separators.
  Alternative (Unicode folding): out of scope; prompts in other scripts fall back with the announcement.
- **R3 Matching**: whole-word sequence match of the phrase's words in the prompt's words. Winner: smallest start
  word index; ties -> most words. Other matched presets (distinct, in order of first appearance, excluding the
  winner and excluding phrases fully inside an earlier accepted match's span) are "also matched". Deterministic, O(words x
  phrases x phrase-length).
- **R4 Table**: auto entries from each preset id (underscores -> spaces, origin `id`) and display name normalised
  (origin `name`), plus curated synonyms (origin `synonym`). Self-check: every phrase non-empty, unique, maps to a
  catalogued preset; duplicates for the same preset are dropped at build; a phrase mapping to two different presets
  is a build-time defect caught by the core check. Curated synonyms are listed with their rationale in
  docs/round5/research/prompt-aliases.md. Intended behaviour changes (the same three in spec Assumptions and Edge
  Cases): "rock" now selects `rock` (MG-635) instead of progressive_rock; "waltz" selects `folk_waltz` (still in 3/4)
  instead of only setting 3/4 on the default; "hip hop" alone selects `boom_bap` instead of the silent
  progressive_trance default, while "lofi hip hop" selects lofi_hiphop. "progressive rock"/"prog rock" keep
  progressive_rock.
- **R5 Fallback**: preset `progressive_trance` (historical default, keeps unmatched prompts' output unchanged);
  announcement: `no genre word in the prompt matched a preset; using the default preset progressive_trance (see:
  midigenesis aliases)`. Alternative (refuse): rejected, generation must still work offline.
- **R6 Studio**: `shell::simpleRequest` gains an optional `gen::PresetResolution*` out-param; the simple compose page
  shows the announcement in its existing status text if a text surface exists; otherwise left as a follow-up. No
  extra dialogs (keyboard access unaffected).
- **R7 Weights for every preset**: `analysis::presetWeightProfiles()` returns one profile per catalogued preset in
  catalogue order. Authored profiles (15) are used as is (`basis = "authored"`). Others are derived by copying the
  weights and targets of an authored profile, chosen by explicit override first, then by family:
  electronic -> techno, ambient -> ambient, classical -> classical, jazz -> jazz, experimental -> experimental;
  overrides chiptune -> synthwave, funk -> rnb, boom_bap -> lofi_hiphop; families with no authored analogue
  (acoustic; popular without override) -> neutral = the common weights only (`basis = "neutral"`). Rationale: the
  authored profiles already encode a family's emphasis (groove-led electronic, texture-led ambient, voice-leading
  classical, swing/syncopation jazz); a neutral profile makes no genre claim. Limitation: derived weights are not
  calibrated per preset; they are guards, not judgements.
- **R8 weightProfileFor**: authored first, then the preset table, else `score.unknown_profile`. Behaviour change:
  campaigns and package export now get weights for the 42 presets that had none (previously an error or empty).
- **R9 CLI analyze**: composite gains `basis` and `source`; default case adds `profileNote`; unknown explicit name
  prints `compositeError`. Exit status unchanged (0).
- **R10 (found in implementation)**: the lead composer (orchestration) accepted only the ten historical presets, so a
  brief text resolving to a newer preset ("pop song") was refused as an unknown genre (test_composer_journey). Its
  genre lookup now covers every catalogued profile. The frozen Round 2 comparative benchmark keeps the genre reading it
  was run with (the earlier 17-entry substring table, local to the benchmark), so its committed report cells stay
  reproducible (prompt P030 "Lo-fi study loop" would otherwise now select lofi_hiphop).
