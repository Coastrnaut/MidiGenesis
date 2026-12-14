# Data model

**Remembered numbers**: metadata entry `merge.numbers` of a song, a compact JSON object. Key: id of a version that was merged into this
line. Value: list of `[from, to, count]`, ascending by `from`: the items `from` … `from + count - 1` of that version have the numbers
`to` … here. An item that is not in the list has the same number here. An entry may be empty; then all numbers are the same.

- Written when a merge gave new numbers, or when the other version brings entries of its own.
- Entries of the other version are taken over and translated to the numbers of this song. Own entries stay.
- Written, empty if need be, when a candidate with new items is taken in part: the version is no parent of the song (amendment 001).
- An entry that cannot be read, or cannot be right, counts as not there: a number twice, or one that the song has not given yet. All
  entries together have at most 1,000,000 numbers.

**Numbers of a merge** (`StagedMerge::numbers`, not stored as such): old number in the other version → number in the merged song, for
every item where they differ.

**Which entry counts** for a common version B: an entry of a version K with B = K or B before K, such that no other such entry lies
between. Only numbers that exist in B are read from it, because later items of K can have the same number as later items of another line.
