# Contract: numbers in a merge

1. An item of the other version that was in the common version has the number that it has in the current song. It is found by the
   remembered numbers of the current song and of the other version; without an entry the numbers are equal.
2. A new item of the other version keeps its number when that number is free in the current song and in the common version, or when the
   current song has the same item: an equal note in the same track, or a track that is equal with all its notes.
   In a song that remembers numbers, only a number that was never given there is free. An item of a version that was taken in part before
   is not new: it has the number, and a track the channel, that it has in the song now (amendment 001).
3. Otherwise it gets the next free number, in ascending order of its old number.
4. These follow: the notes of a track, `preview.sound.<track>`, `engines.bars.<track>`, tracks in region locks, and the chosen tracks of
   a partial merge (the number as the other version has it; only when it has no such track, the number here counts).
5. Two new tracks, one in each version, on the same channel other than 10: the incoming one gets the lowest channel, not 10, that neither
   version uses. None free: it keeps its channel.
6. Result: `renumbered` has the pairs of old and new number of the items that are in the prepared song. The remembered numbers have all.
7. When neither 1 nor 3 gives a different number, the prepared song has the same bytes as without this step.

Replaces in `specs/384-*/contracts/selective-merge.md`: "independently created notes that share an id". Same result for notes; a note
that would come into locked music is a question with "keep current" only.
