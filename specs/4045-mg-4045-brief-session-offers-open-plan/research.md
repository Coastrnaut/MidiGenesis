# Research: a refused brief session offers the plan of the open song

Read in the code of this branch on 2026-12-22.

## D1: Where the plan of the open song is

- **Decision**: the text of the plan panel, through the function that "Start from MGL plan" already uses.
- **Rationale**: a song stores no plan. A song folder keeps the text of the panel as a draft and shows it again when it is opened.
- **Alternatives**: a plan stored with each version of a song: a new stored form for one button.

## D2: When that text is the plan of this song

- **Decision**: it parses and compiles over the song with every lock kept (`compileOverSong`), and its tracks have the same names as those of the song.
- **Rationale**: the panel can hold the plan of another song, because loading a song does not change the text. The compile alone would accept a foreign
  plan when only a chord is locked that both happen to have.
- **Alternatives**: comparing all notes: a song edited by hand would never have a plan, and that is the usual case.

## D3: A button instead of a question

- **Decision**: a button under the message, shown only while there is an offer.
- **Rationale**: a window that asks would stop the person who only wanted to know why; and the test of "nothing without a choice" is that nothing
  happens. The page tells its refusals in one place already.

## D4: What ends an offer

- **Decision**: any start, and any change of the song's content. The change is seen by comparing the song, because the document also tells of a change
  when an edit was refused. The message then says that the song has changed, so that it does not point to a button that is gone.
- **Plan text changed**: seen when the button is used. The panel sends no message to the session for each key.

## D5: The start

- **Decision**: the button calls `startFromPlan`. All checks run again: lock, consent, saving, the question about a saved session.
