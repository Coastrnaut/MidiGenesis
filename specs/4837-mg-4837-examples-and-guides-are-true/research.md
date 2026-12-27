# Research: MG-4837

## R1. Which examples are untrue

All plans in fenced blocks of README.md and `docs/` (without `docs/lab/`) were compiled with build c3c9a59fe9. Untrue: the header example and the harmony example of
`docs/mgl/grammar.md`, each in both copies. In the served reference: `roman_harmony` and `meter_and_tempo`.

- **Decision**: `REGISTER C3..D5` for the piano of the harmony example, `HARMONY loop` for the last section of the header example. With C3..D5 the same build gives no message.
- **Alternative**: remove the cadence. The example teaches it.

## R2. The lint finding

- **Decision**: take it from the messages of the compile the lint already does for the engine finding (seed 1). The words " is declared but not realised" are one constant, used by compile
  and by the lint. **Alternative**: a message code of its own in compile. That would change what repair requests and stored reports see.
- A cadence without any engine track is a different message with a different finding (`lint.directive.no_effect`), so nothing is named twice.

## R3. Sentences

- GENRE: `src/mgl/compiler.cpp` fills engine and instrument (note `mgl.compile.genre_default`). The coverage page already says so; the grammar files now use its words.
- Repeats: `src/mgl/semantic.cpp` refuses anything outside 1..64.

## R4. The served reference

- **Decision**: unchanged bytes here. Two tests that ask for a clean reference now name the one known cadence finding, so a second one fails.
