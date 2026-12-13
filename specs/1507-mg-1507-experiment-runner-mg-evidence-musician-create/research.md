# Research: MG-1507

- **R1 Beat of compound metres.** Decision: dotted quarter in 6/8, 9/8 and 12/8, the rule already used by the accompaniment
  generators. Rejected: grouping 5/8 and 7/8 (a song does not say 2+3 or 3+2).
- **R2 Key at a place.** The generators have the same small search privately. Decision: the catalog gets its own few lines.
  Rejected: one shared header, because `src/generators` is another lane's area and one caller needs no public header.
- **R3 Versions.** Decision: 2 for every operator whose notes can differ in some song. The catalog name stays, because no
  operator was added or removed.
- **R4 Proof of "as before".** A test keeps the old rule as plain code for the x/4 one-key case? Rejected: it would copy the
  operators. Decision: the existing catalog test with its fixed expectations stays unchanged apart from the version list, and
  a new case compares a song with its copy that has the same key entered again at a later bar.
