# Data model: MG-2765

- **Fact**: fixed phrase. F1 `stays byte-unchanged before MG-769`; F2 `fa57165b3`; F3 `api block only`;
  F4 `lines 60-503 unchanged`.
- **Source**: `note` (the note file text) or `ledger` (the record's `wording_note.note` and each string of its `notes`). A source holds a fact
  when the file text (note) or at least one note string (ledger) contains the phrase.
- **Finding**: `MISSING <fact> in <source>`; the test passes when none on the real inputs and each planted input yields
  exactly its expected finding.
