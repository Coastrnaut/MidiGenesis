# Data model: MG-4263

- **Partial merge version**: a normal version with one parent (main's version before the merge), scope text
  `partial-merge <draft version id> <tracks|bars|whole song>`, reason the person's label. Its song has `merge.numbers[<draft version>]`
  (existing MG-3559 format; an empty map when no number changed) and one more record in `merge.decided`.
- **Record of a limited merge** (one element of `merge.decided`, a list; plan D22):

  | Field | Meaning |
  |---|---|
  | `into`, `from` | the version merged into and the other version, both as they were just before that merge |
  | `items` | the settled items, `<kind>:<identity>`; tracks and notes with their numbers in `from` |
  | `gone` | settled items that `from` does not have; numbers of the song that holds the record |
  | `answered` | settled questions whose answer was not the value of `from`; numbers as in `gone` |
  | `complete` | written by a merge with two parents that left nothing open |

  In the stored text the notes among these stand apart as `[first number, count]` pairs, so a whole song stays short.
  Settled means: inside the scope and taken, answered in any way, or already the same on both sides. No notes, no text and
  no hash of them. A record is written only by the commit of a merge or promotion and is never changed later. Undo and
  restore take it away or bring it back with the song. Its size grows with the settled items of each merge; there is no
  separate limit.
- **Common version of an item**: `from` of the newest record that settles it, from the records of both songs, unless the
  history knows a newer one; else the common version of the history. Two versions that disagree and of which neither
  contains the other: the item is asked.
- **Older forms** (plan D23): a merge without a record is worked out from its versions, scope and numbers; the older map
  `{"<draft version>": {"<item>": "<sha256>"}}` under the same key reads as "answered with keep current"; an entry
  that cannot be read is left out, and its merge is worked out like one without a record.
- **Rest**: the items a whole-song stage would take or ask that the limited stage does not; reported, not stored.
- **Earlier partial merge**: a full-parent merge M whose three-way check (D4) finds rest items; reported in
  `earlier_partial`, never stored.
- **Unclear item**: an item of M whose value is neither its first parent's nor the draft's, or whose versions cannot be
  read; reported in `unclear` and asked.
- **Left-over changes of a draft** (cleanup): computed each time, never stored: the target branch's name, the item keys,
  the same grouped by track and bars, and a reason text when it cannot be told (`rest_unknown`).
- Where merge.decided is: in stored versions, and so in portable archives, backups and the canonical JSON output. Not in
  project files, export folders, MIDI or MusicXML.
