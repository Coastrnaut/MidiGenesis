# Research: Earlier sends from every place

1. **Places.** Decision: the four of the spec. Found by looking at each writer: the exchanges and booked requests (role tasks, assistants, Compose of a song with a folder) go into the song's store; the AI panel gives an
   empty folder to its transport, so its Claude Code calls land in `<data folder>/claude-cli/projects/<song number>/provider/claude-cli/`; its Claude API calls land in `<data folder>/claude-api/projects/<key>/`,
   where the key is made from the song number. Alternatives: `provider-calls.jsonl` and `compose-calls` name no song, so they can't answer the question.
2. **Booked request without exchange.** Decision: a booked request that was marked as given to the network, isn't settled as unsent, and that no exchange names, is listed; as cut off when it is open or uncertain. Rationale: the
   exchange is written after the answer, so a stop between leaves only this row. The exchange names its booked request, so nothing is listed twice. The bookings of `studio provider` with a stand-in or a replay are left out by
   their profile names `cli-mock` and `cli-replay`.
3. **Claude Code calls.** Decision: read both files. A start with neither a call record nor "not started" is listed as cut off; "told" (MG-5228) doesn't take it off, because it only ends the notice at the opening.
   Whether it still runs isn't asked: it was sent either way.
4. **New song window.** Decision for the Claude API: use the mark `song-stored` that MG-5284 writes, also while the song is being stored. Decision for Claude Code: one line in `started.jsonl` of the
   window's own number, event `song_stored`, written before the song is stored, only where that file exists. Alternatives: moving the records to the song's folder (a paid record would be rewritten); a new file (one more
   to explain). The window marks both records whatever AI it used last, because a person can change the AI between two asks.
   Added after the outside reading: the mark names one song, so a second song stored from the same window took the calls away from the first. Decision: a list beside it that only grows. Alternative: further lines in the mark; but
   the mark must stay as it is while an answer is taken for another song, and then the second song would not be noted.
5. **An unreadable place.** Decision: named, and the others are still read. A missing folder or file is empty. For the Claude API a missing record beside a cost record with requests counts as unreadable (ruling 367).
   A mark that can't be read in another key counts as unreadable too: that key may be this song's.
6. **Where the data folder is.** Decision: the window gives the folder it uses itself; the command line takes `studioDataFolder()`, which `studio provider` already uses. No folder given counts as unreadable, never as empty.
   The command always adds that studios with `--profile` weren't read: it can't find out whether there is one.
7. **Song without a folder.** Decision: own sentence. The panel then records under a name shared by all such songs, so nothing can be said about one song.
