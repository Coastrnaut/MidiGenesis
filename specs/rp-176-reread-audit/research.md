# Research: Full re-read audit of every counted evidence link (RP-176)

## R1 Unit of parallel work
- Decision: one reader per claim (20 readers), auditing every (reason, work_key) counted under that claim.
- Rationale: claims are the unit of the link records (lit/CXX.json) and of the manuscript argument; 15-29 links per
  claim fits one agent session; disjoint output files.
- Alternatives: one reader per work (299 agents; too many, loses claim context); one reader per reason (80 agents;
  works cited under several reasons of a claim read twice).

## R2 Text extraction
- Decision: `pdftotext -layout -f N -l N` page by page (keeps PDF page numbers for locators); page images read by
  the agent only when a page has no text layer.
- Rationale: pdftotext is installed (Git for Windows mingw64); no Python PDF library is installed and none is
  downloaded (FR-015).
- Alternatives: pypdf or PyMuPDF (not installed; would need a download).

## R3 Hash verification
- Decision: readers recompute sha256 with Python `hashlib` and compare with the manifest; the manifest digest came
  from sources.json (`cache_sha256`).
- Rationale: FR-003; a file that changed since the last review must not be read as if it were the reviewed one.

## R4 Manuscript citation matching
- Decision: `reread_audit.py cites CXX` prints, per counted work, manuscript lines containing the first-author
  surname (NFKD-folded to ASCII, case-insensitive) within 40 characters of the year (with optional a/b suffix);
  readers check each line and add citations the matcher misses.
- Rationale: the manuscript uses author-year citations with diacritics (e.g. "Sörensen") that the link records spell
  without; a deterministic matcher makes SC-006 checkable.
- Alternatives: a citation key in the manuscript (does not exist; would change the manuscript format).

## R5 Severity scale
- Decision: ok / minor / major as in spec FR-005 and Clarifications; link verdict = worst defect severity.
- Rationale: matches the acceptance in docs/lab/paper/ledger.json; minor fixes keep earlier reviews in force, major
  fixes that break the counting rule go through a round-14 review.

## R6 Counting changes
- Decision: a reader never edits a count; it flags `changes_counted`. An independent reviewer writes
  `lit/review-round14-CXX.json` in the existing review format; `integrate.py` (later rounds override earlier ones by
  `review_order`) decides.
- Rationale: keeps `countable()` the only counting rule; round 14 sorts after round 13.

## R7 Regeneration
- Decision: run from `docs/lab/paper`: `python -I tools/integrate.py`, then
  `python -I tools/build_sources.py --offline --pdf-dir C:/GIT/MidiGenesis/docs/lab/pdf`.
- Rationale: these regenerate evidence-register.json, bibliography and sources.json/csv from the records without
  network access; build_sources re-hashes every cached file.

## R8 Engineering opportunities
- Decision: at most 3 per reader, stored in the audit file; RP-177 reads them; RP-176 does not act on them.
