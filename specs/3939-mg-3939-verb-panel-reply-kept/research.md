# Research: MG-3939

## D1: the routes save, the panel shows

- **Decision**: `ApiVerbRoute::send` writes the text right after the provider has answered, before it settles the budget and closes the record.
  The Claude Code route already writes `replies/call-<n>.txt` at that point.
- **Rationale**: nothing between the arrival and the file can fail or refuse. The brief part and later users of the route get it as well.
- **Alternatives considered**: saving in the panel (after the call has crossed two threads; every other user of the route would have to do it again);
  saving in the song's database (would be in the portable archive).

## D2: redacted on writing, for the Claude API

- **Decision**: `redactText` with the default policy and the registered keys, as transcripts. The route reports whether the file equals the reply.
- **Rationale**: this is the rule for text of AI exchanges on disk. MG-3588 decided the raw text for Claude Code (FR-016), and its files stay.
- **Consequence**: a changed file, or a reply over the size limit of the scanner, is not "the full text". The panel says so and asks before closing.

## D3: which failures keep the reply

| Place | Case |
|---|---|
| check of the reply refuses | refused |
| the preview shows a reply that cannot be read, no Apply | refused |
| the candidate cannot be stored; the store of candidates cannot be opened | not stored |
| the folder or the first version of a new song cannot be made | not stored |
| Apply refused: lock, newer version, import of the chart | not applied |
| the call failed but text arrived | not complete |

The second half of the third row is silent today: the preview appears and Apply does nothing.

## D4: where the question is asked

- **Decision**: one function of the panel, `mayLoseReply()`. Callers: the next Send, `AiNewSongWindow::reject` (Close, Escape and the window's
  own button all end there), and the start of `MainWindow::closeEvent`, for every panel under the main window.
- **Rationale**: a window holds one song for its whole life, so there is no other moment at which the panel goes away.
- In the main window the question comes before the song is shut down, so that "No" leaves everything open.

## D5: no opening in another program

Show puts the text into a read-only field of the panel. Starting an editor is a further program and a further place where the text stays.

## D6: not part of this

The brief part (MG-3603) handles its replies in the core. With the Claude API its text is now on the disk; naming that file there is a follow-up.
Reading old saved replies from a list is not asked for.
