# Data model: MG-4263

- **Partial merge version**: a normal version with one parent (the target's head before the merge), scope text
  `partial-merge <draft version id> <tracks|bars>`, reason the person's label. Its song has:
  - `merge.numbers[<draft version id>]` (existing MG-3559 format; an empty map when no number changed);
  - `merge.decided[<draft version id>]`: map item key (`note:<id>`, `chord:<tick>`, `section:<bar>`, `track:<id>`,
    `setting:<name>`) to the sha256 of the draft's stored form of that item (including its position). No notes, no text.
- **Rest**: the items a whole-song stage would take or ask that the limited stage does not; reported, not stored.
- **Earlier partial merge**: a full-parent merge M whose three-way check (D4) finds rest items; reported in
  `earlier_partial`, never stored.
- **Unclear item**: an item of M whose value is neither its first parent's nor the draft's, or whose versions cannot be
  read; reported in `unclear` and asked.
- **Left-over changes of a draft** (cleanup): computed each time, never stored: the target branch's name, the item keys,
  the same grouped by track and bars, and a reason text when it cannot be told (`rest_unknown`).
- Rules: merge.decided entries are written only by a commit; a later partial merge adds to the map; a full merge of a
  draft drops the entries of that draft's versions (they are part of the target then), except when an older program's
  limited merge of that draft is on the target's line: then the entries stay, and new "keep current" answers are added,
  because the older record would offer the items again at every merge. No separate size limit: there is one
  entry per merge or promotion that kept an answer, and each holds only the items answered "keep current". A removed
  item's hash is the fixed word `absent`; a locked item's only answer is not stored.
- Where merge.decided is: in stored versions, and so in portable archives, backups and the canonical JSON output. Not in
  project files, export folders, MIDI or MusicXML.
