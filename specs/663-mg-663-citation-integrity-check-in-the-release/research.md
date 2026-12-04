# Research: Citation integrity check in the release (MG-663, R6-086)

## R1 Counting rule source

- Decision: load `countable`, `norm_key` and `review_order` from `docs/lab/paper/tools/integrate.py` with importlib
  by path; a parity table in the test pins the behaviour.
- Rationale: single source (Clarification Q1); `integrate.py` is stdlib-only and its `main()` is guarded, so importing
  it writes nothing.
- Alternatives: copying the function (drifts silently; rejected); calling `integrate.load_reviews()` (globs relative to
  the working directory, would need `chdir` into the paper; rejected, the ten-line loop is repeated instead).

## R2 Which summary is the target

- Decision: compare with `sources.json` `summary` (counted_links, links_total, contrary_entries, verdicts) and the
  `SOURCES.md` summary line; report `integrate.py`'s provenance-gated count beside `evidence-register.json`
  `verifiedLinks` for information.
- Rationale: the brief names the `sources.json` summary; `build_sources.load_links` counts without the provenance gate.
- Alternatives: comparing with `validation-report.md` text (format less stable; rejected).

## R3 Hash comparison without the builder

- Decision: repeat only the read-only part of `build_sources.py --offline`: sha256 of each cached file against the
  record's recorded hashes (Clarification Q2). Never run the builder (it rewrites `sources.json`, `sources.csv`,
  `SOURCES.md`).
- Cache location: `docs/lab/pdf` (current `build_sources.py` default) then `docs/pdf` (brief wording); a missing
  directory is `cache absent`, not a failure, so CI runs.

## R4 Identifier resolution

- Decision: offline only (Clarification Q3): resolution against `bibliography.bib` and the `sources.json` works and
  their stored resolution cache; no OpenAlex/Crossref/arXiv requests.
- Finding from a dry scan of the real manuscript (2026-12-04): 53 distinct DOIs and 65 arXiv ids; 7 DOIs absent from
  the bibliography (compared systems and related work), 4 DOIs and 2 arXiv ids absent from the register. These are
  reported line by line for the research lead (Q4), not fixed here.

## R5 Network guard

- Decision: the script imports no network module; tests patch `socket.socket.connect`, `socket.create_connection` and
  `socket.getaddrinfo` to record and raise, run the check in-process and assert zero attempts; a static import scan
  backs this up (Q5).

## R6 Exit codes

- Decision: R6-061 table subset: 0 ran (verdict in `result.outcome`), 1 internal, 2 usage, 3 io, 4 parse. No new code.
