# Research: MG-5345

- Decision: a header of words in `timeline`. Rationale: the check lives there, and the overlay and the window may use that part. Alternative: the check
  asks the overlay; timeline would then need arrange, which already needs timeline.
- Decision: the statuses stay a list of words; the core check compares it with the run's own names of proposal statuses. Rationale: a new or renamed
  status turns the test red, and the program gets no new dependency. The task statuses have no such list of names to compare with; they are read from
  the code that stores a run (`src/gui/composer_session.cpp`).
- Decision: the panels take the words without the translation call. Rationale: the program ships no translations, and other shared core texts are
  shown the same way.
- Decision: `specs/532-*` stays as it is. Rationale: that feature is recorded; the new surface is described in this folder.
