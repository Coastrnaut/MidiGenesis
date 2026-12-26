# Texts (defaults for the owner)

CHANGES is "main is now VERSION", with more branches separated by commas. FILE is the path as the person gave it. CAUSE is the message of the failed write.

| When | Text |
|---|---|
| Transcript missing, lines or the commit changed the song | the song was changed (CHANGES); only the transcript FILE was not written (CAUSE); do not run the script again: its edits would be applied twice |
| Transcript missing, `--atomic`, nothing committed | the script did not change 'main'; the draft 'DRAFT' was kept; the transcript FILE was not written (CAUSE) |
| Transcript missing, no line changed the song | no line changed the song; the transcript FILE was not written (CAUSE) |
| Transcript missing, run on a copy | the script ran on a copy; nothing was kept, and the song itself was not changed; the transcript FILE was not written (CAUSE) |
| Transcript missing, versions can't be read | the lines ran; look at the song before you run the script again; the transcript FILE was not written (CAUSE) |
| Line refused, lines kept | line 4 (COMMAND) failed: MESSAGE; 2 lines changed the song and were kept (CHANGES); running the script again applies them again |
| Line refused, `--atomic`, not on a copy | line 4 (COMMAND) failed: MESSAGE; the script did not change 'main'; the draft 'DRAFT' was kept |
| The same, but a line changed `main` in spite of `--atomic` | the text for kept lines, then: ; the draft 'DRAFT' was kept |
| Line refused on a copy, with `--atomic` or after a line that changed the copy | line 4 (COMMAND) failed: MESSAGE; the script ran on a copy; nothing was kept, and the song itself was not changed |
| Line refused, versions can't be read | line 4 (COMMAND) failed: MESSAGE; look at the song before you run the script again: it may have changed (with `--atomic` also: ; the draft 'DRAFT' was kept) |
| Commit refused because `main` moved | the target branch 'main' moved since the script started (head VERSION); nothing was committed; then the text of a refused line with `--atomic` |
| Commit refused for another reason | MESSAGE; then the text of a refused line with `--atomic` |
| Both | the refused line's error comes first, followed by the matching text above |
| Any output file | the output file FILE was not written: CAUSE |
| Folder in the file's place | FILE is a folder; choose another file name |
| File that can't be replaced | FILE cannot be replaced: it is read-only (or the system's own reason) |

Codes: `studio.io.output` (exit 3) for every failed or impossible write. The refused line keeps its own code when the transcript was written.
