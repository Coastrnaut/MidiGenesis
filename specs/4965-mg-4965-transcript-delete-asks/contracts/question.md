# Contract: the question of both buttons

Title: "Delete transcripts". Answers: Yes, No. Preset: No. Escape and the close button: No.

Now (sentences the program already has):

- All (from the song's window "Transcripts"): "Delete all 3 transcripts? The music, its history, candidates and the audit records are kept." 3 is the number of stored entries.
- Kept (from the question for a changed retention time): "Keeping transcripts for 7 days deletes 2 transcript file(s) and shortens 1, removing 3 entr(y/ies) from FOLDER
  now, dated 2026-12-01 to 2026-12-20. Musical work is not touched. Delete them?"

Neither question says that the deletion is final. The fuller wording, with that sentence and both numbers (entries and files), is MG-5094 and waits for the owner. Until then
the question for "all" counts entries, and the note afterwards counts files.

Both: after a refusal the note says "Nothing was deleted." (existing words)

Row for MG-4864's list: `{"gui/provider_studio.cpp", "Delete transcripts", "No", Kind::Risky, "test_mg4965_transcripts_ask_first::allAsksFirst"}`.
