# MG-3593 free slice: frozen chart list and analysis plan (research, 2026-12-14 18:40 EST)

Frozen before any counted run. Changing a song, a fault kind, the seed or a rule below is a new plan with a new date.

## Status of the 17:44 run

Engineering's corpus run of 2026-12-14 17:44 EST (C:/GIT/MidiGenesis-tmp/f1-corpus, seed 3593) used a seed committed in
the same minute as the run (b63df8b7d on feat/mg-3593-chart-check). Its 20 charts were not frozen beforehand, so research
counts it as a development check: its numbers (located 20/20, 0 new errors, 1/20 controls with own errors, 24 variant
copies with 0 false alarms) are not cited as the free test. Its 20 songs are left out of the list below.

## Selection rule

- Pool: industrial-015..200 (industrial-001..014, the older PART form, stay apart) and funk-001..200, less the 20 songs of
  the 17:44 run (176 industrial, 190 funk).
- Draw: Python `random.Random(20261214)`, `sample(industrial, 10)` then `sample(funk, 10)`, pools in id order.
- Fault kind: position i in each draw gets kind i mod 6 in the order syntax_note, unknown_drum, unknown_lane,
  hits_notes, unknown_pattern, truncated (the six kinds of the test code).
- Plant into the effective source (MG-3574 raw_first_pass manifests); the line within a chart is picked by the test
  code's seeded generator and recorded in planted.tsv. Each copy keeps its unplanted twin as the control. The funk
  variant plants (bracket chord in N, mark after an M length, O in a drum grid) run on the 10 funk controls.
- F1 rules version fixed first: mgchart-check/1, timing mgchart-timing/1. A different version is a new plan.

## The 20 charts

| dialect | song | planted kind |
|---|---|---|
| industrial | industrial-039 | syntax_note |
| industrial | industrial-101 | unknown_drum |
| industrial | industrial-111 | unknown_lane |
| industrial | industrial-034 | hits_notes |
| industrial | industrial-024 | unknown_pattern |
| industrial | industrial-081 | truncated |
| industrial | industrial-060 | syntax_note |
| industrial | industrial-200 | unknown_drum |
| industrial | industrial-036 | unknown_lane |
| industrial | industrial-099 | hits_notes |
| funk | funk-149 | syntax_note |
| funk | funk-017 | unknown_drum |
| funk | funk-175 | unknown_lane |
| funk | funk-148 | hits_notes |
| funk | funk-008 | unknown_pattern |
| funk | funk-033 | truncated |
| funk | funk-032 | syntax_note |
| funk | funk-166 | unknown_drum |
| funk | funk-195 | unknown_lane |
| funk | funk-154 | hits_notes |

## Analysis (fixed now)

1. Located: planted code found at the planted line, per copy; reported n/10 per dialect and n/20.
2. New errors: errors on a planted copy at lines other than the planted line and its documented consequences (lines of
   a pattern made unreadable by an unknown lane), reported apart from consequence errors.
3. Controls: controls with errors of their own are listed by song and excluded from item 2's denominator, not dropped.
4. Variants: funk variant copies and false alarms, n of n.
5. The 400 table: raw reply and effective source accepted, per dialect, with industrial 001-014 apart and raw_from
   reported; each song counted once.
6. Process outcomes only; no claim about music quality (RP-242 rule 13). No inference beyond these counts; no rerun on a
   miss: a miss is reported as found.

The engineering change needed: the corpus case takes this list (song and kind per row) instead of drawing by seed 3593.

## Ruling on the counted run (research, 2026-12-14 EST)

Run: C:/GIT/MidiGenesis-tmp/f1-corpus/counted (list.tsv sha256 c78d4dbd…46fa1, the 20 rows above in order; binary from
feat/mg-3593-chart-check 997b3248f, sha256 18ca03fa…a043; rules mgchart-check/1, timing mgchart-timing/1, line seed
20261214). Research checked list.tsv row by row against this plan, and out/planted.tsv, variants.tsv and summary.txt.

1. Located: industrial 10/10, funk 10/10, 20/20, each at its planted line (truncated at line 0, the whole-file code).
2. New errors on the 19 copies with clean controls: 0. Consequence errors are reported apart and do not count against
   located (item 1) or as new errors (item 2): 15 on those copies (industrial-111 5, funk-175 3, funk-195 7), all on
   unknown-lane plants, as the plan names. industrial-036 (unknown_lane) also has 7 consequence errors, set apart with
   its control.
3. Controls with errors of their own: 1, industrial-036 (1 error); listed, not dropped; its plant was located.
4. Funk variants: 26 copies, 0 false alarms.
5. The 400 table: byte-identical to the 17:44 development run (deterministic; it does not depend on the draw): accepted
   raw / effective source: industrial 001-014 14/14 and 14/14, industrial 015-200 172/186 and 174/186, funk 196/200 and
   196/200, all 382/400 and 384/400; raw_from = reply folders for all 400. Range per lane unassessed (no lane manifest).
   The 20:36/21:07 before/after split stays open (needs build times).

Ruling: the free slice passes on items 1-4. Process outcomes only; no claim about music quality.
