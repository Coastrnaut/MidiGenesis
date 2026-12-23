# Contract: studio session record (MG-4207)

- Every completed, failed or refused exchange of the composer session and AI song flow chains appends one MG-490 row
  to the open, writable song (none for a read-only or legacy song).
- With the song's transcripts on, the same exchange keeps one MG-491 transcript (redacted, encrypted); off: none.
- Status line on failure: "Not kept with the song: <what> (<code>)".
- Tools > Transcripts: `transcriptControlsDialog`; `transcriptEmptyLabel` text when the list is empty:
  - off: "No transcripts: transcripts are off for this song. Switch on Keep encrypted transcripts to keep new AI exchanges."
  - on, cannot encrypt: "No transcripts: this computer cannot encrypt transcripts, so none are kept."
  - on: "No transcripts kept yet: none since they were switched on, or kept ones expired or were deleted."
- Expiry message: "%n expired transcript(s) removed; the music and the record of each exchange are kept."
