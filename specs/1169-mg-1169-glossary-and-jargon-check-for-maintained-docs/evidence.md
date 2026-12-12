# Evidence: MG-1169 glossary and jargon check

Slot-1, branch feat/mg-1003-1185-gov, Release Ninja build (agent-ninja-release).

- Real tree (SC-001, SC-002, FR-015): `mg_repo_check jargon` prints `jargon: 0 findings in 74 docs` in about 0.3 s
  (limit 10 s). One note only: `unused glossary entry: EBR` (kept: the scope names EBR; a note never fails, FR-014).
  Before the doc edits the same run found 592 findings (122 missing README openings, 10 pattern lines, the rest
  undefined abbreviations); after the two-capital rule and the glossary, the remaining ones were fixed in the docs by
  backticking code words (`TUNE`, `PRE`, `EF BB BF`), lower-casing emphasis words (ONE, FAKE, ORIGINAL), and
  rewording the two README pattern lines (tests/fixtures/mg1127, tests/r6/gate_workflow/fixtures) into plain words.
- Planted cases (SC-003, FR-010): `docs.jargon_check_negative` on tests/docs/jargon/planted exits 1 and names
  `undefined.md:3: undefined-abbreviation: QZX`, `pattern/README.md:5: readme-regex:` and
  `list.txt:6: missing-listed-path: missing/README.md`; it prints `jargon negative: OK`.
- Self-test (`docs.jargon_check_selftest`): 12 planted cases pass (clean tree, used entries, undefined abbreviation
  with file and line, one-letter labels as ids, glossed label counted as used, README pattern and missing opening,
  missing listed path, unused entry as a note, glossary definition abbreviation and pattern, wildcard list, unreadable
  allowed words, bad option).
- First list (FR-004): 74 docs = docs/glossary.md, docs/lab/engineering/README.md, 60 READMEs outside specs/ and
  docs/lab/ (planted folders and the six sha256-pinned READMEs left out, named in the list's comment) and 12
  docs/<folder>/*.md pages. Every listed README now opens with `What this is:` and `How to run it:`.
- Rules (FR-012): the check uses plain string steps only (no `<regex>` include in jargon.cpp); the rules files
  (maintained-docs.txt, allowed-words.txt, the glossary) hold no pattern.
- Round wording: `mg_repo_check round-wording --check` still prints `round wording: OK`; the new text names no round
  word (test names with a round prefix are described in plain words instead).
