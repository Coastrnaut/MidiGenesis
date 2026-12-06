# Data model: MG-747

- **CritiqueCheck**: statements (mg.critique.statement/1), matches (mg.critique.match/1), counts {supported,
  contradicted, unsupported, not_checkable, total}, outcome (`all_supported` when contradicted + unsupported = 0, else
  `unsupported_present`).
- **CommentaryCheck** (in CriticReport): state (`checked` | `unchecked`), check (CritiqueCheck), marked (text with
  marks), reason (why unchecked; empty otherwise).
- **DiffCheck entry**: change index, statement, counts, labels of its expected-claim statements.
- **Studio result** (`mg.critique.check/1`): schema, statements, matches, counts, outcome, facts_source (file|song),
  facts (the fact set used, song mode only), marked.
