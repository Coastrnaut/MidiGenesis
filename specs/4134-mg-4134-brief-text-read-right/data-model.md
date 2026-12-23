# Data model: MG-4134

- RequestReading 3 (`NoteValues`) covers: whole words (MG-3948), the metre rule (MG-3952), and now the spoken tempo form, tempo corrections
  and refusals ([contracts/reading3.md](contracts/reading3.md)). Values 1 and 2 are unchanged.
- SongBrief.reading: unchanged (absent, 2 or 3). The studio writes 3 when a new or changed text's readings differ, now also in the tempo.
- BriefReadBack.notes: list of lines, in text order; empty for every request without a refusal or a correction. JSON key `notes` only when
  not empty; text lines "read-back note: <line>" after the field lines.
