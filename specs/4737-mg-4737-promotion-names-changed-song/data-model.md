# Data Model (MG-4737)

Nothing is stored. All values are worked out from stored versions.

**NotesGone**: a part (number, name), its bars (from 1, ascending) and how many notes.

**NewerNotesGone**: the older version (revision and its number) and the parts. Present only when at least one note goes.

**ChangedSinceDraft**

| Field | Content | Source |
|---|---|---|
| chords | parts written over chords that changed | MG-1240 finding |
| parts | parts of the draft in another key or metre (and chords, when not named above) | MG-3050 finding |
| plan | what changed in the plan, as short names | new |
| newer | newer notes that would go | new |

**PromotionShown** (Run controls only): the version of the draft and the version of the song that the question was about. Held while the
question is open, used once.

Empty when nothing was found; then no route says anything.
