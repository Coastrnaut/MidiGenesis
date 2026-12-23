# Data Model: MG-2585

## EmptyKind (extended)
Never | NoWorkspace | NoNotes | NoLibrarySongs | NoSectionNotes (new) | NoSession (new)
- NoSectionNotes: song empty -> NoNotes state; section index valid and section empty while the song has content -> section state; else not empty.
- NoSession: empty when no live and no restored session; reason only, no action.

## Help view fields (per id, panel then tab)
name, help, home (current text else home-type words), Panels group (group name, else "not listed"), keys (else "not listed").

## Home-type words
studio "a Studio page"; contextual "shown where it is needed"; settings "Settings: <homeTarget>"; panels "the Panels tab"; palette "the command palette".
