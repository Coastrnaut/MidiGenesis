# Research: MG-1017

## R1 Placement
- Decision: a `sources` command group in mg_evidence (`sources check`), compiled into mg_evidence_lib only when
  MG-1013's research-tools option is ON.
- Rationale: same envelope, exit codes and test style as the other evidence commands; the planning note named
  tools/evidence; the release path (release.cpp) can later swap its Python step for this command at X06.
- Alternatives: a separate executable (more build plumbing, no gain); a CMake script (regex-heavy bib parsing and
  sha256 of many files are awkward in CMake).

## R2 Rule as data
- Decision: `rule-v1.json` encodes integrate.py's three functions as data: `countable` = all of
  identity starts with "ok", locator_checked starts with "yes", finding_accurate starts with "yes", verdict equals
  "supports" (case-insensitive); plus link access must equal "full_text" (citations.py's extra condition);
  `norm_key` = trim + lowercase; `review_order` = numeric order of the `roundN` part of the file name; verdict map
  reject->rejected, partial/weak->partial, supports->not_counted, other->itself or unreviewed.
- Rationale: FR-003; the rule is small and stable; a version field lets the equivalence test flag a method mismatch.
- Alternatives: parse integrate.py (still code-by-path), keep Python (contradicts F36).

## R3 Identifier extraction
- Decision: port citations.py's DOI_RE, ARXIV_RE, GROUP_RE, KEY_RE and CITE_RE with std::regex (ECMAScript,
  icase where the Python used re.I) and the same normalizers; the bib parser follows parse_bib's line rules.
- Risk: std::regex differences (no `\b` issues in ECMAScript; lookbehind unused). The equivalence test on the
  planted roots and a unit table of tricky ids (trailing punctuation, versioned arXiv, old-style arXiv ids) guard it.

## R4 Redaction
- Decision: apply the Clarifications patterns to every string value of the output document and to the md view
  before writing, counting replacements; sha256 fields named `*sha256*` are exempt.

## R5 Equivalence
- Decision: `equivalence_test.cmake` copies each MG-663 planted root to a scratch folder, runs
  `python -I scripts/experiments/citations.py --paper-dir R --rule-file docs/lab/paper/tools/integrate.py --json`
  (the only docs/lab/paper file read, read-only, as the MG-663 tests do) and
  `mg_evidence sources check --paper-dir R --json`, and compares the finding sets (keys: kind+id+status; recount:
  difference fields and per-reason counts; cache: work_key+status) and exit codes. Python is found by CMake's
  Python3 (same guard as the MG-663 tests); without Python the test is not registered.

## R6 Callers (AC04), from a repository search on 2026-12-09
- citations.py: tests/r6/paper/citations/citations.cmake:5 (4 governance tests), tools/evidence/release.cpp:622
  (release step), scripts/experiments/evidence.py:899 (reads its output), tests/r6/r7/release_check.py:49,
  docs/lab/round6/tools/blocks/a1_evidence_pipeline.py:365 (text list), tests/governance/r7/thin_wrappers_test.cmake:2.
  Proposed: port (active).
- docs/lab/paper/tools/integrate.py (counting rule; research tool): rule folded into rule-v1.json; disposition
  research-decides.
- build_sources.py, reread_audit.py, citation_health.py: research-decides; downloads.py, oa.py (network): retire
  proposed (F38 deferred). Exact callers are listed in dispositions.tsv at implement time from a fresh search.
