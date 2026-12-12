# Wording check: eight ledger items (2026-12-12, EST)

Each case listed in the research ledger was checked against the manuscript (MS), the technical report (TR), the claim
records, README.md and the guides. Line numbers are those of `research/paper` at 47970e3cb. P numbers are rows of
`manuscript-patches.tsv`; E numbers are proposals for engineering in `engineering-wording.tsv`. In both files `\n` is a
line break. Apply the P rows in order, with line endings read as LF. Column `occurrences` says how often the old text
occurs; replace every one. All P rows were test-applied in order to the files on `research/paper`. Nothing is applied yet.

**Left out on purpose.** The passages on E04 and on the count of newly backed reasons (MS 1128-1136, MS Section 8.2 item
20(a), TR table row E04 and note 2, TR 1708-1720) follow ruling §178, whose E04 part is withdrawn. Another agent rewrites
them under ruling §184: the count is six and meets the threshold exactly, stated with "exploratory", "no margin" and
"most of the six are narrow". No patch here touches them.

## RP-492 Verification is not musical effect (7 cases)

- c308, c399: correct. MS evidence labels (Section 1 table), and RC1 results named by build (Section 8.3, item 1).
- c312: correct. MS Section 5.4 limits X4 to refusals at the checked granularity; no undo result is claimed.
- c395, c401, c405: correct. MS Section 8.2 item 15 says the link count is not a measure of support; the References note separates read copy and edition.
- c398, c416: correct. MS names the source of each X8 count (Table 7, source column) and says which runs did not happen (Section 6.2, Section 8.3 item 28).
- c402 (DAW handoff): no "four examples" claim in the paper. A different fault was found: P01-P04. MS 189, 288, 391 and TR 2063 say no export was opened in a DAW, but the repository records an automated REAPER 7.86 import of 41 MIDI files on 2026-12-01 (MG-104). MS 1753, "no use inside a DAW was tested", stays right.
- c404, c446: correct. No pass count is used as evidence about answer content (MS Section 8.2, items 8 and 19).
- c413: correct. MS, `docs/guides/ai-composer.md` and `docs/lab/songwriter-guide.md` give no genre ban and no "more turns" advice.

**Proposed rule.** No claim guide file exists; rules are kept in `docs/lab/paper/rules/`. Text for a new file
`RP-492-claim-and-coverage-wording.md`:

1. A passed check is reported as that check only. It is not evidence that the music is better.
   Why: integrity, replay and lock results were read as musical results. From: RP-492 c308, c404.
2. A claim names the raw result or committed record behind it, the build and the settings.
   Why: one version number can hide different engines or settings. From: RP-492 c399.
3. For a source, say which of these holds: copy held, edition checked, stated by the author, read by us.
   Why: a complete reference list does not show support. From: RP-492 c395.
4. A row without a result names its later run, or says there is none.
   Why: an empty row was read as a null result. From: RP-492 c398.

## RP-588 Narrowed C19, C20 and validation claims (3 cases)

- i21905 (C19): correct at `evidence/literature/C19.json:4` and `argument-nodes/C19.md`.
- i21910 (C20): correct at `evidence/literature/C20.json:4`, `argument-nodes/C20.md`, `argument-map.md` pillar P4 and MS Section 9. README.md is a little wider than the evidence: E1 (engineering).
- i22218 (validation): correct in C05-R3 (`C05.json`) and MS Section 3.2; missing in `argument-nodes/C05.md`: P05.
