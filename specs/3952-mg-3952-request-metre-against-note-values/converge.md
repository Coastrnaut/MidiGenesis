# Outside converge: MG-3952

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps** (2)

Entry points:
- Command line: `midigenesis generate --prompt` src/cli/main.cpp:460 (also :807, :861, :928) -> `ai::compileNewPrompt` src/ai/ai.cpp:1001
  (newest reading, `kNewestRequestReading = NoteValues`, include/midigenesis/ai/ai.h:236) -> `compilePrompt` -> ai.cpp:1062-1067
  `statedMeterInPrompt` ai.cpp:944 (conflict line ai.cpp:976). Read-back preview: src/ai/brief_readback.cpp:60 prints the conflicts.
- Studio window: brief -> plan, src/gui/studio_shell.cpp:1231/1245/1252 and src/gui/ai_song_flow.cpp:201 -> `composer::planDraftFromBrief`
  -> src/composer/brief.cpp:1165/1177/1193 `meterFromText(b.prompt, briefReading(b))` -> brief.cpp:941-945 (same rule).
  The note: src/gui/brief_panel.cpp:255 `composer::requestNotes` -> brief.cpp:902-910 -> `ai::requestNoteLines` (ai.cpp:1247, includes the
  conflicts). `studio` CLI: src/cli/studio/studio_song.cpp:802.
- Stored briefs: brief.cpp:119 marks a text whose metre readings differ; older readings keep the old regex (ai.cpp:1068-1069).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 note value is no metre | main.cpp:460 -> ai.cpp:1001 -> :1063 -> :944 | ai.prompt_meter_note_words (tier_gate, Passed) | - | met |
| FR-002 note/describing words, published | ai.cpp:944 lists; docs/cli/README.md:5035-5040 | ai.prompt_meter_note_words (Passed) | published list in README; not test-checked (doc) | met |
| FR-003 first valid fraction is the metre | ai.cpp:944 | ai.prompt_meter_note_words (Passed) | - | met |
| FR-004 impossible metre: no metre and one note | ai.cpp:976 -> CLI conflicts; studio brief_panel.cpp:255 | ai.prompt_meter_note_words (Passed): checks no metre and one conflict that contains the fraction | "metre 0/4 in the text is not used: a metre has 1 to 32 beats" (ai.cpp:976): only the fraction is checked, not the sentence; the studio note line is not checked by any test | gap (low): promise sentence and studio note unchecked |
| FR-005 studio and CLI one rule, waltz included | brief.cpp:941-945 calls ai::statedMeterInPrompt | ai.prompt_meter_readers_agree (Passed) | - | met |
| FR-006 new vs stored, mark value 3 | brief.cpp:119, ai.cpp:1062/1068 | ai.prompt_meter_replay (Passed) | - | met |
| FR-007 field/option wins; nothing sent | brief.cpp:1165/1177 (b.meter first); no provider code on the path | ai.prompt_meter_note_words / readers_agree (Passed) | - | met |
| SC-001 table rows + planted earlier pattern fails | as FR-001 | ai.prompt_meter_note_words (Passed); plant present-pattern red (group-logs/g1/plants-result.txt) | - | met |
| SC-002 0/4 and 33/4: 0 metres, 1 note | as FR-004 | ai.prompt_meter_note_words (Passed); plant zero-accepted red | - | met |
| SC-003 20 of 20 agree | as FR-005 | ai.prompt_meter_readers_agree (Passed); planted "only one reader corrected" (T007) never ran: group-logs/g1/plant-3952-one-reader-only.log shows build error C2220 at brief.cpp(941), then the tests ran on the old binary (100% passed) | - | gap (medium): T007 plant claim not proven |
| SC-004 0 recorded hashes change | stored route kept (ai.cpp:1068) | ai.prompt_meter_replay (Passed); plant stored-brief-new-rule red; product guards 4707 passed | - | met |

Gaps: 2. No money, consent/egress or lost-work gap. The earlier Phase 8 Convergence tasks stay as they are (T012's test-audit rows exist now
under the names ai.prompt_meter_*, tests/test-audit.tsv:4056-4058).
