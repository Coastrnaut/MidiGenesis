# Research: MG-1590

- Decision: make the failure real with a second SQLite connection holding `BEGIN IMMEDIATE` on the song database, as
  tests/gui/test_studio_disk_fault.cpp does (about 5 s busy timeout per save). Rationale: no test seam in product code.
- Decision: one helper `noteSaveOutcome(Status)` in the service appends the not-saved note; decision texts use their own
  saved / not-saved sentences. Alternative: a core helper (not needed: the texts are studio-only).
