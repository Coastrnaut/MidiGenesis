# Research decisions: RP-180

## D1 Batch lookups instead of single gets
- Decision: look up register works with `filter=openalex:W1|W2|...` (up to 50 ids per call, 0.0001 USD per call) and
  `filter=doi:...|...` for works with a DOI but no index id; single gets only for leftovers.
- Rationale: about 14 batch calls cost ~0.0014 USD and finish in seconds; 645 single gets are free but slow and
  rate-limited. Both are metered and logged.
- Alternatives: single gets only (slow); keyword search per work (1000x the cost).

## D2 Version of record detection
- Decision: first read the work's own `locations` (a location with version publishedVersion in a journal or
  conference source); only for register preprints without one, run one title search (0.001 USD) restricted to
  non-repository sources, accepted on first-author surname plus normalized-title match (Clarifications). Stop when the
  lead bucket would pass 0.20 USD, leaving 0.10 for verifiers.
- Alternatives: Crossref title query (unmetered but less precise for proceedings); skip (misses reference updates).

## D3 Citing works
- Decision: one `cites:<id>` page (25 per page, newest first, 0.0001 USD) per counted work with an index id; recent =
  published 2025 or later; up to 5 listed per counted work in the report.
- Rationale: cheapest route to newer and contrary work (RP-179 D1).

## D4 Fact-audit slicing
- Decision: five slices by manuscript sections (line ranges in review2/BRIEF-fact-audit.md): A abstract, 1-2 and
  Appendix D (related work); B 3, Appendix C and E (system); C 4-5 and Appendix F (method, results); D Appendix G
  (results detail); E 6-10, statements, references and Appendices A, B, H, I, J.
  Each agent writes only its own `review2/fact-audit-<slice>.json`; the lead alone edits the manuscript.
- Rationale: disjoint files, roughly equal sizes; code statements concentrate in B, numbers in C.

## D5 Referee lenses and assignment
- Decision: cc (computational creativity/composition practice), pl (PL/DSL design), rse (research software
  engineering/reproducibility), law (music copyright/licensing), daw (DAW/production practice); 8 claims each chosen by
  fit, every claim read by two referees (assignment table in tasks.md).
- Rationale: these communities were absent from RP-179; 2x coverage matches RP-179.

## D6 Budget split
- Decision: pass 0.80; referees 5 x 0.10; lead (data build + lead) and verifiers share 0.30 in one bucket; floor 0.03.
- Rationale: owner's request to build more data from OpenAlex; RP-179 spent 0.027 of 0.60, so the cap is ample.
