# Research: MG-4284

## R1: every caller of the tempo-word reading (main 8e4407646f)

| Place | Route | Verdict |
|-------|-------|---------|
| `src/cli/main.cpp:458`, the request of `generate` | ranges | right: a new song |
| `src/cli/main.cpp:806`, the printed tempo line | ranges | right: the same reading as the request |
| `src/cli/main.cpp:860`, the notice about an unused tempo word | ranges | right: the same reading as the request |
| `src/evolution/lab_commands.cpp:138`, repeating a song | given by the caller | right: ranges for a request marked with it, otherwise the older route, so that stored songs keep their bytes |
| `src/ai/brief_readback.cpp:60`, the preview | none, so the older one | **wrong**: repaired here |
| `src/cli/main.cpp:845`, the notice about unsupported words | none needed: it reads only which words are tempo words | right: they are taken off the list of ignored words |
| `src/ai/brief_readback.cpp:125`, the preview's list of unresolved words | none needed: the same | right |
| `tests/core_standalone/brief_tempo_words_mg1405_check.cpp` | both, named | right: it checks both routes |
| `tests/core_standalone/brief_readback_check.cpp:132` | ranges, named | right: it compares the preview with the reading of a new song |

## R2: where is it repaired?

- **Decision**: at the preview's call.
- **Rationale**: one word at one place. The other callers are right.
- **Alternatives considered**: make the newer route the default. A caller that repeats a stored song without naming a route would then change
  its bytes without a sign.

## R3: the explanation

- **Decision**: for a word with a range: the range and the preset; for a moderate word: "default of preset", as before.
- **Rationale**: `generate` prints the range too, so both outputs can be compared.
- **Alternatives considered**: keep "low end of preset" (false for 80 BPM in a preset that starts at 128).

## R4: a second difference, not repaired here

`generate` reads a brief as a new brief before the tempo words, so that a length in words counts. The preview leaves this step out. Tried with
"slow waltz, two minutes long": the preview says 72 bars by default, the song has 53 bars. It is a known limit of this feature and has its own id, MG-4299.
The same missing step leaves out the part of a catalogued instrument that the brief names: the preview's "read-back instruments" can lack a part that
the song gets (read by reader OO, 2026-12-23, not reproduced). It belongs to MG-4299 too.

## R5: the public pages

`docs/guides/engines.md` (the passage on tempo words) said that the preview does not know the ranges yet. That was true before this feature; the
sentence changes with it. No other page under `docs/cli`, `docs/guides`, `docs/mgl` or `docs/mcp` describes the tempo line of `--read-back`.
