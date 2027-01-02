# Contract: promotion preview timing and conflicts (MG-3025, additive to MG-2481)

```text
struct NoteSpan { MusicalPosition position; Tick length = 0; };
struct NoteTiming { StableId note = 0; std::optional<NoteSpan> before, after; };
struct ConflictingEdit { MergeItemKind kind; std::string identity, reason; std::optional<NoteChange> target, candidate; };
// new PromotionPreview members
std::vector<NoteTiming> timing;          // timing[i].note == notes[i].note
std::vector<ConflictingEdit> conflicts;  // as stagePromotion reports them; empty without a target
bool targetCompared = false;
std::string conflictsUnknown;            // why the conflicts could not be checked (a code)
std::string detailText() const;
```

`detailText()`, one line each:

- `note 7: 3.1.0 len 480 -> 3.3.0 len 480`; `-` for a side without the note; ` (same place; the bar count changed)` when only the meter moved it
- `conflict note 7 (both_changed): target pitch; candidate pitch, start` (`added`, `removed`, or `no field` for a side whose note is as before)
- `conflict chord 1920 (both_changed)` for anything that is no note
- in place of conflict lines: `no conflicting edits`, `no target compared` or `conflicts could not be checked (<code>)`

`previewWholeDraft` (MG-5379) is the same with the last version that candidate and target share as `base`; `previewPromotion` keeps the first parent.

`previewPromotion`'s signature, states, errors and `text()` are unchanged. Nothing is stored or promoted.
