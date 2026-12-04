# Tasks: MG-064 Prompt compiler

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-064/`.

- [x] T001 Write tests in tests/unit/test_ai.cpp (red recorded in .autonomy/evidence/MG-061/red-phase-build.log)
- [x] T002 Implement compilePrompt
- [x] T003 Green; gate Debug/Release; record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.

## Follow-up (2026-12-03, defect fix after research RP-164 X8)

Research X8 found the rule-based key reading missed the stated key in 12 of the 30 MG-286 tuning prompts (hyphenated
or spelled accidentals such as "B-flat", "F-sharp"; bare tonics such as "in E", "in C") and fell back silently to the
genre default key. spec.md and plan.md are unchanged; this follow-up records the fix.

- [x] T004 Red: `core.prompt_key` (tests/core_standalone/prompt_key_check.cpp) over all 30 tuning phrasings, 21 further
  phrasings and 11 no-key controls; red log .autonomy/evidence/MG-064/fix-prompt-key-red.log (18 of 30 read)
- [x] T005 Current key grammar documented in include/midigenesis/ai/ai.h: accidentals "#", "♯", "♭", "b", "-sharp",
  " sharp", "-flat", " flat"; a bare tonic is major; short forms ("in E", "in Em", "in G maj", "key of A") need a
  capital note letter after "in", "key" or "key of", so the article in "in a dark mood" is never a key
- [x] T006 Announced default: `FallbackReport::keyNote`, `ai::keyAnnouncement`, `midigenesis generate --prompt` prints
  "prompt key: ..." or "notice: key not stated; using <key> (default of preset <id>)" and stores it as project
  metadata `promptKey`; CTests cli.prompt_key_bare / _flat / _default
- [x] T007 Golden stability: every key the Round 1 grammar read is read identically (tested); the MG-286 comparative
  benchmark pins `PromptKeyGrammar::Round1` so its committed report and real-model cells stay reproducible
- [x] T008 Green: .autonomy/evidence/MG-064/fix-prompt-key-green.log (30 of 30 read)

## Follow-up (2026-12-03, tempo reading after research RP-164 X8)

Research X8 reported rule-parser tempo adherence of 1/30 for `generate --prompt TEXT`. The 30 MG-286 tuning texts state
no tempo (the tempo is a separate hint withheld from the text), so that figure is set by design; the reading itself
still missed most written tempo phrasings ("92 beats per minute", "tempo 140", "BPM: 128", "96-bpm"), read a range as
its upper bound, read "1200 bpm" as 200, and used the preset default tempo silently. spec.md and plan.md are unchanged;
this follow-up records the fix.

- [x] T009 Red: `core.prompt_tempo` (tests/core_standalone/prompt_tempo_check.cpp) over the 30 tuning texts, the 30
  tuning prompts with their hint written in 11 rotating phrasings, 22 further phrasings and 17 no-tempo controls;
  red log .autonomy/evidence/MG-064/fix-prompt-tempo-red.log (texts 0/30 read; written hints 9/30 read)
- [x] T010 Current tempo grammar documented in include/midigenesis/ai/ai.h and docs/guides/prompt-aliases.md: units
  "bpm", "beats per minute", "beats a minute" (spaces or one hyphen before); tempo words "tempo", "tempo of", "bpm"
  before the number; ranges read as the midpoint; 2-3 digit integer part that starts a word; tempo words such as
  "slow" or "fast" are not read (no word-to-BPM mapping exists)
- [x] T011 Announced tempo: `FallbackReport::tempoNote`, `ai::tempoAnnouncement`, `midigenesis generate --prompt` prints
  "prompt tempo: ..." (with "midpoint of the range" / "clamped to 40-200 BPM") or "notice: tempo not stated; using <n>
  BPM (default of preset <id>)" and stores it as project metadata `promptTempo`; CTests cli.prompt_tempo_stated /
  _range / _default / _override
- [x] T012 Golden stability: every tempo the Round 1 grammar read from a number that starts a word is read identically
  (tested); the MG-286 comparative benchmark pins `PromptTempoGrammar::Round1`
- [x] T013 Green: .autonomy/evidence/MG-064/fix-prompt-tempo-green.log (written hints 30/30 read; texts 0/30, all 30
  announce the preset default)
