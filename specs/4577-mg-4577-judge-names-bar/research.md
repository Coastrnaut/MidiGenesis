# Research: MG-4577

## R1. What each finding says today (by reading at 59a1d5d98b)

| Finding | Place today | New |
|---|---|---|
| silence | time of the first | bars |
| copied_bars, equal_chorus | none | longest run |
| clashes | up to 6 times with lanes | bars with lanes, total |
| machine_off | first time | bars with lane |
| range | first time for each lane | bars with lane |
| stuck_note | time of the longest | bars with lane |
| three_hands | none | bars |
| unreadable, warnings | text with line | chart lines |
| length, few_lanes, own_parts, track_layout, no_end, flat_loudness | none | whole song |
| read-back stuck_notes, keyswitches, kick_bass_lock | none | bars |
| read-back swing, ghost gap, hat spread, chop lengths, horn stabs | none | whole song, with lanes |
| read-back "not measured", "not applicable" | none | no place |

## R2. In the sentence or beside it?

- **Decision**: beside it. **Rationale**: the judge is a port of an older one; its tests compare sentences, and records store them.
- **Alternative**: rewrite the sentences under a new rule name `mg.factory.judge/2`. Cleaner to read, but every reader and stored comparison moves.

## R3. Which run of copied bars?

- **Decision**: the longest. **Rationale**: one hint that shows the pattern; the total is given. **Alternative**: all copied bars; often half the song.

## R4. Proving old songs again (after the second reading, by reading at 59a1d5d98b)

- `factory reprove` makes the record anew and compares every field; one more field gives `reprove.decision_differs`. **Decision**: a mark in the record.
  **Alternative**: ignore the new fields in the comparison; then a wrong place would never be found.

## R5. The longest run

- By research's script: with the model A B A C D B A E and the first equal bar, the run has 2 bars in place of 8. **Decision**: a fixed distance.
  **Alternative**: allow overlap; a loop of one bar would then "repeat itself" from bar 2 on, which tells nobody anything.

## R6. Texts for an AI

- Research read the factory's prompts, briefs, cells, notes and review scripts and found no judge sentence in them. Open: studio windows, MCP tools and the
  rest of `src/ai`. **Decision**: a requirement with a test, and T001 stays. (State before the code; the open part is closed below.)
- **T001, by reading at f385cfb5a1**: no sentence of a finding names a bar; the five that give a place give clock times.
- **The open part, closed by the test** (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, list E, read at cd0451833d): The source files that read the judge's result, a song's record or a place are analysis/factory_judge.cpp, analysis/song_silence.cpp, cli/factory_post_cli.cpp and orchestration/factory_parity.cpp, factory_post.cpp, factory_rebuild.cpp, factory_reprove.cpp and factory_takes.cpp; none is in src/gui, src/mcp or src/ai. `core.mg4577.not_for_ai` keeps this list and turns red for a new one.
- Readers of the judge's result, a song's record and the stored reasons:

| Reader | What it takes | For whom |
|---|---|---|
| `orchestration/factory_post.cpp` | writes the record; the song's state and check pass the reasons on; delivery copies the record beside the song; the index takes the facts | program, person |
| `orchestration/factory_reprove.cpp`, `factory_parity.cpp`, `factory_rebuild.cpp`, `factory_takes.cpp` | the whole record, codes, hashes, codes | program |
| `orchestration/factory_notes.cpp`, `gui/factory_panel.cpp` | codes, remarks and facts from the song's log, not from the record | person |
| `cli/factory_post_cli.cpp` | the codes of the reasons; the whole record with `--json` | person |
| `analysis/song_silence.cpp` | the song as the judge sees it, no finding | chart check |

- None of them writes a text for an AI. `src/ai`, `src/mcp`, `factory_prompt.cpp`, `factory_ask_plan.cpp` and the studio's ask window don't read the record or the
  judge; no script in `scripts/` does. "(fed back to the writer)" in a sentence of the judge is only its wording.
- So there is no request to compare. **Decision**: the test `core.mg4577.not_for_ai` holds the list of readers; a new one turns it red until somebody has looked at it.
