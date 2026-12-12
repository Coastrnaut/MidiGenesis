# Evidence: MG-1169 glossary and jargon check

Slot-1, branch feat/mg-1003-1185-gov, Release Ninja build (agent-ninja-release).

- Real tree (SC-001, SC-002, FR-015): `mg_repo_check jargon` prints `jargon: 0 findings in 46 docs` in about 0.3 s
  (limit 10 s). Notes only: `unused glossary entry: EBR` and `SHA` (kept; a note never fails, FR-014). Before the
  28 READMEs under history-named folders left the list (no_round_wording growth), the run covered 74 docs with 0
  findings; those READMEs keep their opening section.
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
- First list (FR-004): 46 docs = docs/glossary.md, docs/lab/engineering/README.md, 32 READMEs outside specs/ and
  docs/lab/ and 12 docs/<folder>/*.md pages. Left out, named in the list's comments: planted folders, the six
  sha256-pinned READMEs and 28 READMEs under history-named folders (added by the rename features). All 60 edited
  READMEs open with `What this is:` and `How to run it:`.
- Registration: the three tests are judged by exit code (no pass pattern, `governance.r6_test_honesty`), registered
  at the end of tests/repo_check/CMakeLists.txt so no other registration line moves, with three new rows in
  tests/test-audit.tsv (`governance.test_audit_complete`); `jargon` is in the recorded subcommand list.
- Rules (FR-012): the check uses plain string steps only (no `<regex>` include in jargon.cpp); the rules files
  (maintained-docs.txt, allowed-words.txt, the glossary) hold no pattern.
- Round wording: `mg_repo_check round-wording --check` still prints `round wording: OK`; the new text names no round
  word (test names with a round prefix are described in plain words instead).
