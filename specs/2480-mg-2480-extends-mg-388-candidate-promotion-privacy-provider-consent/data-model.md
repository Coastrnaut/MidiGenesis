# Data model: MG-2480

- SharedFieldRow {field, covers, count}; field in tempo | metre | key | title | note_events | chords | sections | locks |
  constraints | song_sections | track_summaries | withheld; count >= 0; covers is plain text, no note content.
- Refusal report: the MG-690 merge-action report (conflicts [kind, identity, reason], incoming_revision,
  ancestor_revision, target, candidate).
