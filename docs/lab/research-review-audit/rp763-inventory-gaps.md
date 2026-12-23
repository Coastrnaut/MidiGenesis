# RP-763: gaps of the idea inventory (group R71, 2026-12-23)

## Method (written before the search)

- **Question.** Which ideas that the inventory of 2026-12-11 called missing or partly done exist now, are planned,
  were rejected, or are lost?
- **Ideas looked at one by one.** The six first-pass lists that RP-763 names (findings w25:38 to w25:43): the files
  `docs/lab/idea-inventory/parts/<part>/missing.md` for the parts a, b1, b2, c, d and e, and every row that
  `merged/ideas.tsv` marks "missing" or "partly done" in those parts.
- **Ideas looked at by script only.** The 1,879 ideas that had no destination in the packet. The script looks for the
  destination that later passes gave them and for its state in the ledgers today.
- **Fixed versions.** Engineering side: `origin/main` at `496b67fb6a`. Research side: `origin/research/paper` at
  `0671198db4`.
- **States.** *exists*: a passed item, or code at a named line, does what the idea asks. *planned*: an open item in one
  of the two ledgers covers it. *rejected*: a named text or owner decision turns it down. *partly*: one named part
  exists and another does not. *lost*: none of these was found by id and by at least two different words.
- **Rule for doubt.** A title that sounds alike is not enough: scope or acceptance must cover the idea. If I could not
  tell, the state is "open".

### Two planted statements, to test the method

- P1 (true): "The command line flag to accept a plan value (R-IDEA-5313) has an engineering id."
- P2 (false): "The opt-in AI mark in exported files (R-IDEA-22002) has no engineering id and is lost."

The method works only if it answers *exists* or *planned* for both.
