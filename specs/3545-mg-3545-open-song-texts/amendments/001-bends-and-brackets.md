# Amendment 001 (2026-12-13)

The reference program of FR-003, `build_song.py`, was corrected on 2026-12-12 at 23:17, after the reader was written. FR-003 asks for the same result, so the reader follows. Two things changed.

**Bends go by the real start of the notes.** A note can start a few ticks early or late. Before, a fall or a `BEND` went back to 0 at a fixed place, 40 or 30 ticks after its end, so the next note could start bent.

- The pitch is back at 0 at the latest where the next note really starts, unless another movement has begun by then.
- A movement that starts with a note starts with it, also when the note is early.
- Where two movements overlap, the later one counts while it runs.
- A note that is written to start inside a movement stays bent. That is meant: for example a band that slides down together.

`DIP`, `BEND`, `/` and `\` all use this one path.

**Brackets without a number count once.** `(C2 . C3 C2)` was refused as "cannot read note"; it is now the four steps inside it.

**Acceptance**

1. Given a fall and a next note that starts early, when the text is read, then no bend other than 0 lies on or after the real start of that note.
2. Given two overlapping movements, then from the start of the later one only its values are there, and the pitch goes back to 0 once.
3. Given a note that is written to start inside a `BEND`, then the `BEND` is complete.
4. Given the song texts of the project, then all notes, bends and controllers equal those of `build_song.py`.

Test: `midi.song_text` (`bendsGoByTheRealStarts`, `bracketsWithoutNumber`), written, not run. The two reference files beside the test were written again with the corrected `build_song.py`.

Hand trial on 2026-12-13, with the command line and `build_song.py` in a scratch folder: 105 song texts, 427,400 notes, 29,081 bends, 25,479 controllers, no difference. Before the bracket rule two of them (038 and 054) differed, because nine lines were not read.

This amendment was written directly. The eight Spec Kit steps are checked again for this feature later in the same list.
