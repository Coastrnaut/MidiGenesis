# Data model: MG-3450

- **Kind**: name | health | place | contact (stable lower-case names).
- **Finding**: kind; offset and length (bytes in the sentence, UTF-8); words (the bytes at the span); suggestion
  ("[a name]", "[a health detail]", "[a place]", "[contact details]"). Findings are sorted by offset and never overlap
  (on overlap the longer span is kept, then the earlier).
- **Review**: sentenceSha256 (64 lower-case hex); findings. flagged() = findings not empty.
- **Choice**: keep | sanitise | edit | cancel. Only keep lets a flagged sentence be sent; sanitise makes a new sentence
  that is prepared again.
- **Run.personalKept**: the sentence sha256 values the person kept in this run (in memory with the run).
- **Step row `personal`** (only when flagged): `{"count": N, "kinds": {"name": n, ...}, "choice": "kept"}`; no words.
