# Texts for the AI that change with VOICING

VOICING is heard since MG-1518. The registered prompt versions stay byte for byte; a new version says the following.

| place | today | new version |
|---|---|---|
| src/mgl/examples.cpp:143 (model reference) | "VOICING does not change the notes: validation warns" | "VOICING CLOSE, OPEN, DROP2, DROP3 or SPREAD shapes the chords of pad, piano, chords, strings and similar ENGINE tracks" |
| src/orchestration/prompt_kit.cpp:53, 271 | "do not rely on FOLLOW, VARIATION, DEVELOPMENT, VOICING or ..." | the list without VOICING |
| src/orchestration/prompt_kit.cpp:233, 291 | "... VOICING and FOLLOW are recorded but not generated/realised" | the sentence without VOICING |
| src/orchestration/prompt_kit.cpp:554 | word list of constructs that are not heard | without "VOICING" |
| src/mgl/grammar_export.cpp:99, docs/mgl/grammar/mgl-1.ebnf and mgl-1.grammar.json | "Recorded; engines voice the chords." | changed with the language revision (T018) |

Word with one example line: `HARMONY main { C | Am | F | G; VOICING DROP2 }`. Heard only on ENGINE tracks that play chords of three or more
different notes; not on leads, winds, brass, bass and drums. CADENCE and locked notes win.

Further words (MG-1409, 1478, 1519, 1465, 1404) follow in a second list when they are built.
