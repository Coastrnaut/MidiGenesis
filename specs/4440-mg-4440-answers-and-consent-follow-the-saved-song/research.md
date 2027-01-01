# Research: Answers and consent follow a song from "New song with AI"

## R1. One ID, a link, or moving

- **Decision**: the saved song gets the ID of the temporary song.
- **Rationale**: consent (Claude Code: `consents[ID]` in the settings; Claude API: `consent.json` below the ID's fingerprint), records and answers are all found by this one value. Nothing has to be copied, so a crash in between can't lose or double anything.
- **Alternatives**: move the folder at Apply (a send that is still running writes into the old one; a failed move needs a repair); a list "this song also has the answers of that ID" (a second record, and every reader must know it); copy the consent (two consents, and withdrawing
  must find both).

## R2. May an ID be given?

- `WorkspaceService::create` takes its ID from the generator (`src/workspace/service.cpp:449`), and nothing derives anything from the moment of its making. The ID of the temporary song comes from the same generator, so it is as unique as any other.
- The temporary store in memory ends with the window. The open song and the temporary one have the same ID for a short time. The places that compare IDs of open songs were read: `copy_notice.cpp:40-45` asks for the open song only, and `mainwindow.cpp:389` adds the address of the service.

## R3. Used once

- The window can live on after a save (MG-4260 FR-029) and a second save is possible when the first song was stored but not opened (`ai_new_song_window.cpp:202-205` refuses only when a song is open). So the ID is renewed after each successful save.

## R4. What is stored for Claude Code

- `replies/call-N.txt`, or `call-N-2.txt` and so on (MG-4373), and `call-N.stream.jsonl` for a call without a usable answer; `calls.jsonl` with one line per started call: number, action, model, start, failure code, `reply_path`, `stream_path`. `reply_path` is in the line of each call whose answer was stored (`src/qt/cli_studio_route.cpp:110`);
  older lines have only the number.
- Call numbers can come twice after lost settings (MG-4373). So a row is joined by the path first, and by the number only when the line has no path and the number is in one line only.

## R5. The Claude API

- Its folder holds the consent and records without text (`src/ai/api_verb_route.cpp:297-320`; privacy guide, "Where copies are kept"). There is no text to list. A list of calls without text would look like lost answers.

## R6. Where the person looks

- The tab AI verbs is where they asked. The AI activity view reads the song's own records only and is part of the core without files outside the song.
