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
