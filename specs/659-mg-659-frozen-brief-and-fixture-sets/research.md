# Research: Frozen brief and fixture sets (MG-659, R6-004)

## R1 Hash convention
- Decision: sha256 per file over committed LF bytes; set hash = sha256 of sorted `<sha256>  <path>` lines joined with
  LF, as in the R6-245 seal file.
- Rationale: one convention for both sets; `-text` in .gitattributes keeps working-copy bytes equal to the blob.
- Alternatives: Merkle tree (unnecessary for 74 files); git blob ids (tie hashes to git internals).

## R2 Where the main set lives
- Decision: tests/fixtures/r6/main/.
- Rationale: the holdout check refuses any path but sealed.sha256 under holdout/; one subfolder takes one attribute.
- Alternatives: files directly in tests/fixtures/r6/ (mixes with schema and seal).

## R3 Seeded target draw
- Decision: Python `random.Random(20261203)` with `randrange` and `choice` in a fixed order.
- Rationale: both are stable across Python 3 releases (seeded Mersenne Twister, `_randbelow`); the check redraws.
- Alternatives: hand-chosen targets (not "from the seed family"); a hash-based draw (harder to read).

## R4 Stacked constraint levels
- Decision: level 1 = tempo, metre, key in prose; level 2 adds length; level 3 adds sections.
- Rationale: matches the "stacked explicit constraints" question (inventory C01-R1) and uses the schema's
  `stated_in_text` flag directly.

## R5 Paraphrase versus template
- Decision: each brief is written individually; a guard refuses any shared 6+ word sentence.
- Rationale: the X2 briefs were one template; R6 experiments need varied phrasing.

## R6 Song-brief relation
- Decision: song NN realises brief NN (key, tempo, metre, bars, sections), using written themes and offline engines.
- Rationale: gives every experiment a target-satisfying reference per brief and makes song-side targets checkable.
- Alternatives: songs unrelated to the briefs (loses the reference role).

## R7 Fixture change after a registered run
- Decision: compare `fixture_set_sha256` / `fixture_manifest_sha256` recorded in Round 6 result JSON files with the
  current manifest; a mismatch needs a deviations.md naming the current hash.
- Rationale: the reuse key of the runner and the release (R6-090) includes the fixture-set hash.

## R8 Authoring-time MGL validation
- Decision: validate each song with the offline product validator (MCP `mgl.validate`) while writing; record the
  result in the evidence.
- Rationale: research-only kind has no native build in the slot; the R6-230 evidence build compiles them later.
