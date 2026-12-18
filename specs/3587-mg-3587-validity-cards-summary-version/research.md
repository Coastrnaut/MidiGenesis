# Research: MG-3587

- Decision: render with the shipped `midigenesis_ws studio metrics card --all --results` (the call `mg_evidence cards check`
  makes). Rationale: hold 0 says "no number recomputed"; the shipped renderer is the producer of the committed pages.
  Alternatives: call `mg_evidence cards check` (also checks the registry chain and the summary counts; a wider check, and
  its failure names no hold); re-derive the pages (recomputation, rejected).
- Decision: compare all pages, not only index.md. Rationale: the acceptance says "the rendering"; 134 small files cost
  well under a second. Alternative: index.md only (weaker).
- Decision: hold 3 by the lead's default reading (spec Clarifications). Alternative: wait for research (blocks the slot;
  rejected under the standing autonomy rule; research may amend).
- Decision: planted copies hold only the three governed paths under DATA; git reads stay on ROOT. Rationale: small copies,
  no repository writes.
