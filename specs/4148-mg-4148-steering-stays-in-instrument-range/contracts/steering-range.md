# Contract: range of steered notes and the sentence of a preview

1. Let `I` be `noteRangeInSong(song, role, program)` and `R` be `roleRangeInSong(song, role, program)`.
   - no `I`: the range is `R`;
   - the overlap of `I` and `R` has 12 semitones or more: the overlap;
   - otherwise: `I`.
2. Every new note of a steered track that is not a drum or percussion track lies in this range.
3. Without a steering choice the range is `R`, as before.
4. Sentence of a preview in which nothing changes (offline engine):
   - all refused: `Refused: REASON.`
   - some refused: `No alternative changes the song; N of M were refused: REASON.`
   - none refused: `Nothing would change; there is nothing to create.`
   REASON is the reason of the first refused alternative in words, or its code when there are no words.
