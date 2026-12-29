# Research: MG-5320

## R1. Where to repair

- Decision: teach the text rules what an escape is.
- Rationale: one place for every route; works for JSON that stands between other text, for cut JSON and for JSON inside JSON; a text without a finding keeps its bytes.
- Alternatives considered:
  - Mask each value before the JSON is written. Every place that writes JSON would have to do it, and the next one could forget it.
  - Read the JSON, mask each value, write it again. It misses JSON between other text and tool answers that were cut at their size limit, and writing again can change numbers and the order of keys, so the fingerprints of old requests.

## R2. Backslash n: line break or folder?

- `C:\music\new` holds `\n` as well. Nothing in the text says which one it is.
- Decision: at a start both readings are taken, so more is masked. At the end of a path the reading "folder" is taken, so the path goes as a whole.
- An e-mail address (ruling 521): the first letter may be the escape's or the address's. Both go and `n` is written, so nothing is told and nothing breaks.
- Known cost: the first word of the line after a path is lost to the model, as today.

## R3. Measurement

- Program: `leak3.cpp`, 20 kinds, 15 surroundings, plain, in JSON, in JSON inside JSON, with the masking code of 2f787f2fe8. Result: `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5320-today.txt`. "OUT": the value is in the masked text. "+broken": the JSON can't be read any more, or a letter beside the value is gone.
- The same table becomes the test `core.mg5320_json_text`.
- Three kinds (`/home`, `/data`, `~/`) go out in plain text too when a backslash or a control character other than tab, line break and carriage return stands directly before them. Changed here: both count as a place where a path can begin (`homeBoundary`).
- Second measurement, after the outside reading: `leak4.cpp`, result in `mg-5320-today2.txt`. A break inside `Bearer`, `api_key =` and `"password" :` lets the value out in JSON at both depths; plain text is masked. A model's answer `{"note": "first\nlead 1 is softer"}`: sent the first time with "lead 1"; given back to the program with "Velvet Lead"; sent again with "Velvet Lead". The same answer as plain text, or with the name directly after a quote mark, is masked.

## R4. Routes

- The table is in the spec. Found by reading every place that builds a message (`turns`) or a tool answer, and every caller of `sanitizeRequest`: the provider factory's privacy layer, the batch sender and the Claude Code route. No send goes around it.
- Answers sent back: `src/ai/provider/toolloop.cpp` (the text beside a tool call, and an answer the model paused), with the tracks attached in `src/orchestration/coordinator.cpp`; `src/orchestration/full_song_workflow.cpp` (windows with feedback), started with a model only by `tests/tools/real_validation.cpp`, because the command line and MCP choose the offline variant. No tracks attached: `src/ai/provider/structured.cpp` (quick prompt), `src/orchestration/llm_song_plan.cpp` (plan repair and continuation), `src/evolution/comparative_benchmark.cpp`. `src/qt/claude.cpp` sends Claude's own blocks back only when the masked text still equals them, else the masked text.
- Region request: `src/orchestration/contextual_actions.cpp` writes the person's words as `text`; `src/gui/ai_connection.cpp` sends it.
- Album bible: `src/composer/album.cpp` allows a line break only in the concept, which is sent as plain text.
- Plan for the roles: `song.plan` gives formatted MGL; a line begins with a keyword or a closing bracket.

## R5. Fingerprints and expected values

- Values that can move: a request text with a backslash before a letter of n, t, r, b, f, u, with `\"` after a path, with an e-mail address or a value that begins with one of these letters after a backslash, with `/` or `~/` after a backslash or a control character, or with a break written as an escape inside `Bearer`, `api_key =` or `"password" :`. None is expected to move except lines in the list of `core.redaction_parity`.
- Listed on 2026-12-29 (T004), before the build: today's step and the new one over 115,560 texts from tests/ (files, lines, string values of JSON files, string literals of the C++ tests), user names "Greta", "Tim" and "Nina". 157 texts come out differently, none of them an expected value: the tests of this feature and of the parity table (42 with mg4717_own_names), CMake and Python scripts, the exported grammar (kept now), and texts that hold a path before `\"`. In all of them the quote mark stays, the drive letter goes with its path, or the grammar's own text stays. One test text that goes through the masking moves, `C:[path]` to `[path]` in tests/core_standalone/r6_tool_result_redaction_check.cpp; the test checks that the path is gone, which stays true. No recorded request, request hash or checkpoint moves. Full list: `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5320/moved.txt`.
- Run again on 2026-12-29 on the mended code (31fcb60505), because the order of the passes had changed: the same 115,560 texts, the same 157 come out differently, the same results. List: `moved2.txt` in the same folder.
- Random checks with small programs on 31fcb60505 (not a test in the repository). 6,000,000 texts of made-up private values, escapes and quote marks at four depths: no JSON damaged, none changes when it is masked twice. 6,000,000 more with names of tracks and listed secrets among them, through `sanitizeRequest`: no JSON damaged (today 1,194,590). A second masking changes 150,508 of these (today 144,082): a track name glued to a key or a path (`Velvet Leadapi_key=x`) can only be seen as a word once that is replaced.
- Today's step and the new one compared: of 700,000 random texts without names of tracks 3 show more than before, of 700,000 with names of tracks and listed secrets 81. In all of them values are glued to one another without a blank; ruling 522 lets them stay, because closing them damaged JSON. The kinds:
  - A path glued to `api_key="x"` in JSON, `api_key=\"x\"~/a/b`: the key goes, `~/a/b` stays. Today the path goes and the key itself stays in this place. In plain text both go.
  - `api_key=`, an escaped blank and a value glued to a second `api_key=`: the first takes the second with it, and the value after the blank stays.
  - A path glued to an escape and the name of a track, and a second path glued to that: `D:/quint\nnova/home/quint/x` becomes `[path] 1/home/quint/x`. The name is found now, and the blank in its stand-in "pad 1" ends the first path.
  - The same in plain text when a server's or folder's name is a letter n, t, r, b or f and the name of a track: with the track "Nova", `\\nnova\songs\` becomes `\\npad 1\songs\`. Today the same happens to `\\nova\songs\`.
- Stored transcripts are masked before they are stored and aren't checked again when they are read (`src/workspace/transcripts.cpp`).

## R6. Which tracks and settings the box uses

- The AI connection builds its chain with the default privacy settings, track names not shared. The panel has no sender in the product; when it gets one it goes through the same factory. So the box uses the same default.
