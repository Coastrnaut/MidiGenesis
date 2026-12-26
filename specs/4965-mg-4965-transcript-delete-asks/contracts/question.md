# Contract: the question of both buttons

Title: "Delete transcripts". Answers: Yes, No. Preset: No. Escape and the close button: No.

Now (sentences the program already has):

- All (from the song's window "Transcripts"): "Delete all 3 transcripts? The music, its history, candidates and the audit records are kept." 3 is the number of stored entries.
- Kept (from the question for a changed retention time): "Keeping transcripts for 7 days deletes 2 transcript file(s) and shortens 1, removing 3 entr(y/ies) from FOLDER
  now, dated 2026-12-01 to 2026-12-20. Musical work is not touched. Delete them?"

Waiting for the owner (FR-008, on the branch feat/mg-4965-wording):

- All: "Delete all transcripts? 3 transcript entries in 2 files, dated 2026-12-01 to 2026-12-20, will be deleted from FOLDER. They can't be brought back. Musical work is not touched."
- Kept: "Delete the kept transcripts? 3 transcript entries in 2 files, dated 2026-12-01 to 2026-12-20, will be deleted from FOLDER. They can't be brought
  back. Musical work is not touched."
- With files that stay with fewer entries, after the first sentence about them: "1 of these files stays with its other entries."
  (more than one: "2 of these files stay with their other entries.")
- "1 transcript entry", "1 file" for one. Without a readable date, ", dated ... to ...," is left out.

Both: after a refusal the note says "Nothing was deleted." (existing words)

Row for MG-4864's list: `{"gui/provider_studio.cpp", "Delete transcripts", "No", Kind::Risky, "test_mg4965_transcripts_ask_first::allAsksFirst"}`.
