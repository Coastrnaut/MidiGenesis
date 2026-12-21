# Research: import preview

- **Finding**: roles come from channel and program (`inferRole`), from marks of the product's own files, and the bass from
  its register (`openSong`). A tune on a flute, violin or piano is therefore never Lead.
- **Finding**: the melody measures read the first track with the role Lead.
- **Decision**: after a choice exactly one part is Lead; former leads become Other. **Alternatives**: keep them Lead (then
  an earlier part still wins, and the choice is ignored); reorder parts (changes the file's order).
- **Decision**: apply the choice after the unsaved-song question and before `completeOpenedSong` runs, so the instrument
  remarks see the final roles. **Check**: without a choice nothing before that call changes.
- **Decision**: the preview opens when a person picked the file in a dialog, or when a test installs an answer for it.
  **Rationale**: paths handed over by other code have nobody in front of the window; existing tests keep their meaning.
