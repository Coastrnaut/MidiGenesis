# Research: Real private marks (MG-4303)

Read in the code at `c5a5429958`; nothing was run. Sources for the routes: research's pages "What each AI route really sends" and "What every
MCP tool gives" (branch `research/paper`, 2026-12-23).

## D1. Where the mark is stored

- **Decision**: in the score, metadata key `privacy.marks`, a sorted compact JSON list, absent when there is no mark.
- **Rationale**: the score is what every way of saving carries (`saveProject`, revision envelope, archive, backup, song file). Region locks
  (`locks.regions`) already live this way and keep songs without locks byte for byte the same.
- **Alternatives**: a workspace table (lost in a song file and in a copied song; reachable only with a workspace); a flag on track, section and
  note (no place for a range of bars or the whole song; the flag on a rebuilt track is lost without a trace); a file beside the song (gets lost).

## D2. Older program versions

- **Decision**: a song with a mark is written with document version 2. Songs without marks stay at version 1. Removing the last mark goes back to 1.
- **Rationale**: `compositionFromJson` refuses a version that is newer than it knows (`schema.unknown_version`). An unknown metadata key alone would
  be ignored, and the old version would send the part. Version 2 without readable marks is the sign for "missing", so it counts as private.
- **Alternatives**: a new metadata key only (unsafe); version 2 for all songs (changes every file and fingerprint).

## D3. Undo, redo, restore

- **Decision**: join by mark number. Marks of the version returned to keep that version's place; marks that exist only now stay; marks that exist only
  there come back.
- **Rationale**: `service.cpp` (about line 126) already carries region locks over such steps, so a carry step exists. Joining can only protect more.
- **Alternatives**: marks as normal undo steps (one undo too many opens a part without a word); marks never touched by undo (wrong place after an undone
  "insert bars").
- **Consequence**: a restored version can have another content fingerprint than the old one if marks were joined. The restore record says so.

## D4. Merge and promotion

- **Decision**: join both sides. The same number with two different places keeps both; the second gets a new number. Never a conflict to answer.
- **Rationale**: locks aren't merged (MG-4155) because a lock left out does no harm. A mark left out does.

## D5. Marks and the whole history

- **Decision**: for a read by an AI, the marks of that version and the present marks of all branch heads apply. A track mark works by track number. A range of
  bars from another version is applied by the numbers of the notes it covers there and by its place; if the bars before it have changed, so that
  the place can't be found for certain, that version is refused.
- **Rationale**: `song.read` can read any branch. A mark set today would otherwise be passed by reading yesterday's version.

- **Also**: setting and removing a mark writes it to every branch whose newest version is the person's, in one transaction. An older program version then can't open
  these branches. A draft of a role or assistant (author `agent:`) keeps its version: about ten places find a waiting draft by its newest version and its author, so a
  version of the person on top would hide it and break its approval. It is protected by the present marks of the other branches, and gets the marks when it is
  taken over. Removal is recorded, so that such a draft doesn't hold a mark that is gone.
- **Speed**: the stored score is read as text first. Without the key `privacy.marks` and with document version 1 there is no mark. Results are kept by content
  fingerprint, because stored versions never change.

## D6. Where the gate stands

- **Decision**: a layer outside the budget layer (a refusal costs nothing and counts no call), and a second small check directly around the adapter. Both ask
  for the present marks through a function, not through a stored value.
- **Rationale**: the chain is adapter, account, budget, privacy, audit, validation from inside to outside. The budget layer repeats a request after a
  rate limit, below the outer layers; a mark set during the wait would be missed. If the inner check refuses, the reservation is returned as "not sent".
- **Alternatives**: only at each route (a new route can forget it); only inside (cost is booked first).

## D7. How a request says what it holds

- **Decision**: a field of the request that is never sent and never part of its fingerprint, like the existing list of song tracks: "no song", or "full" (stage 2: or "cleaned"), the
  mark fingerprint, and the source of the present marks (D13). No value means refuse. The test entry point has no exception, because it is the default value of the entry field.
- **Rationale**: request texts and stored fingerprints of songs without marks stay the same (FR-018). Research's rule 5 (saved requests compare fingerprints) holds.

## D8. Fingerprints and version tokens

- **Decision**: for songs with marks, a request holds the fingerprint of the cleaned copy (`buildVerbRequest` writes `score=` from the full song today), and
  MCP gives a neutral handle, valid for the running server, which it translates back to the token `w1-<number>-<hash>`.
- **Rationale**: a fingerprint of the full song confirms a guess and shows each change in the private part. The real token is still needed inside, to refuse stale changes.

## D9. Leave out or refuse

- **Decision**: leave out only where the text is built from notes and numbers. Refuse where the whole chart, plan or score is needed.
- **Rationale**: a chart text holds the part in patterns, comments and the lane list, and the answer replaces the whole chart: a missing part would be deleted.
  For the same reason research forbids placeholders in the score of `song.read` (ruling on MG-4322).
- **Alternatives**: rewrite the chart without the part (needs its own id: writer, reader and putting the part back must be proven); let the person send the part
  "just this once" (a mark that can be passed by one click isn't a promise; the person can remove the mark).
- **Other refusals of the route table**: if the chosen section or part is itself marked, nothing is left that the request could be about. A brief
  or example taken from such a song can hold the part in words that the program can't find. A route that doesn't say what it sends can't be checked.

## D10. What a cleaned copy holds

- **Decision**: marked tracks are gone. In marked ranges notes (also those that only sound into them), controllers and text events are gone. Chord symbols in every bar
  marked on any track, or in which a marked track sounds, are gone. A section that touches a range marked on all tracks is gone. A motif is
  gone if any of its notes is marked. Tempo changes inside a range marked on all tracks are gone; metre changes stay. Metadata: only keys of an
  allowed list stay; chart text, comments, author, engine records and lock reasons go. Track and note numbers and seed are given anew.
- **Rationale**: an allowed list can't forget a new metadata key. New numbers hide gaps (FR-007).
- **Alternatives**: the existing `buildScopedContext` (judges by the start of a note, keeps chords and section names of private bars, sends how many
  items were withheld).

## D11. Files without marks

- **Decision**: chart and plan text written from a song with marks begins with the fixed comment line `// midigenesis-private: this text comes from a song with private parts`.
  The program's formatter keeps this one line although it drops other comments (`mgl.fmt.comments_dropped`). A text with it is private as a whole.
- **Rationale**: `midigenesis_mcp` opens `.mgl` files, which hold no score and so no marks. Without the line, an export into its folder would open the part.
- **Limit**: a person can delete the line. MIDI, sheet music and audio get no line; the export says so.

## D13. Who knows the present marks

- **Decision**: the request brings the source. The builder of the text has the song in hand; nobody else knows for certain which song it was.
- **Rationale**: the chain of the AI connection is kept between requests, and the window can open another song meanwhile.
- **Alternatives**: a function given when the chain is built (wrong song after a change of song); a list of all open songs in the program (hidden state, unclear end of life).

## D14. Edits that move or copy marked music

- **Decision**: one function compares the song before and after a step: moved notes keep their numbers, so the marked range follows them; new notes that repeat
  marked music (same steps and rhythm, also at another pitch) get a mark. It runs where a step is stored, in the workspace and in a song file alike. Copies into another
  song are marked by the two places that make them.
- **Rationale**: about ten editors can move or copy notes, and the next one would forget it. A function at the one commit path can't be forgotten.
- **Alternatives**: a call in every editor (kept only for copies into another song, where the function can't see the source).
- **Limit**: a copy shorter than three notes of a longer marked part isn't recognised by its content.

## D12. Order with the open faults

- **Decision**: stage 1 waits for none of them; stage 2 comes after MG-4314, MG-4323, MG-4315 and MG-4322.
- **Rationale**: "what is shown is what is sent" must be true before the line about private parts can be trusted; leaving out names needs the names' way back.

## Open points for the builders

- Whether every use of the unused functions is really a test (search by name only so far).
- Whether developer programs that send (`tests/tools/real_validation.cpp`, not shipped) state their content: they must, or they are refused by the gate.
- Whether the album arm, the pairwise judge and the autonomy loop can reach a real provider in the product. Research found no such route; the gate closes them either way.
