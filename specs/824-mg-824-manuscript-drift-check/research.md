# Research: Manuscript drift check

## R1 Placement
- Decision: a `drift-check` subcommand of evidence.py (the plan's Files list).
- Rationale: owner rule (few Python files); it reads the MG-821 fragment format defined there.

## R2 Normalisation
- Decision: LF line endings and trailing spaces removed per line before comparing; nothing else.
- Rationale: the prompt's "byte compare after LF normalisation" plus the benign whitespace class (trailing spaces a
  Markdown editor adds); any other change inside a region is drift.
- Alternatives: whitespace-insensitive compare; rejected, it could hide a reflowed table cell.

## R3 Results-section end
- Decision: the closing marker, or the next heading line when no closing marker follows.
- Rationale: the prompt names only the opening marker; a heading always ends a section in the manuscript.

## R4 Fixture source
- Decision: build fixture manuscripts at test time from the real manuscript (read only) with committed synthetic
  fragments; never commit a copy of the manuscript.
- Rationale: the prompt's data rule; a committed copy would drift from the research-owned paper.
