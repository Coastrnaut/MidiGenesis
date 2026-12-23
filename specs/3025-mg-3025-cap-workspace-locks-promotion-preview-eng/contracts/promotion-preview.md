# Contract: promotion preview timing and conflicts (MG-3025, additive to MG-2481)

```text
struct NoteSpan { MusicalPosition position; Tick length = 0; };
struct NoteTiming { StableId note = 0; std::optional<NoteSpan> before, after; };
struct ConflictingEdit { StableId note = 0; DiffKind targetKind, candidateKind;
                         std::vector<std::string> targetFields, candidateFields; };
// new PromotionPreview members
std::vector<NoteTiming> timing;          // timing[i].note == notes[i].note
std::vector<ConflictingEdit> conflicts;  // ascending note id; empty without a target
bool targetCompared = false;
std::string detailText() const;          // one line per changed note "note N: 3.1.0 len 480 -> 3.3.0 len 480",
                                         // then "conflict note N: target pitch; candidate start" lines,
                                         // or "no conflicting edits" / "no target compared"
```

`previewPromotion`'s signature, states, errors and `text()` are unchanged. Nothing is stored or promoted.
