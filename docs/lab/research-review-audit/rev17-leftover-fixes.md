# REV-17 leftover fixes: "MIDI cannot represent" and C17 years (2026-12-09)

Scope: the two REV-17 items that [rev18-reconciliation.md](rev18-reconciliation.md) (rows REV-17, C08, C17 and
item 7) scheduled for after the rewrite. Findings: [rev17-findings.csv](rev17-findings.csv) rows 8, 84 and 105.
This file proposes text only. It edits neither manuscript.md nor C17.json.

## 0. State found

Commit 1cb810f3d ([rev17-leftovers.md](rev17-leftovers.md)) already replaced the three phrasings and the C17 years.
So `docs/lab/paper/manuscript.md` no longer contains "MIDI cannot represent". This pass re-checks that text and
lists what is still wrong:

- Fixes 1-3 (the three phrasings): true as applied. No further change.
- Fix 4: the Section 3.8 sentence added in the same commit blames the file format for a loss that is our writer's.
- Fix 5: one C17.json record still says "2018-2021".

## 1. What SMF 1.0 can and cannot carry

Basis: the Standard MIDI Files 1.0 specification (MIDI Association RP-001, source S085) and the MIDI 1.0 channel
message layout. The RP-001 PDF is not in the repository (source-register.md S085 is an open owner action), so this
check rests on the message layout and on the REV-12 loss table
([rev12-metric-validity.md](rev12-metric-validity.md) section 3), not on a fresh read of the PDF.

Cannot carry natively:
- Which note a note-off ends. A note-off (8n, or 9n with velocity 0) holds only channel, key and velocity. Two
  same-key note-ons on one channel can be stored, but the reader must guess the pairing (first-in or last-in).
- A chord map, motif records, note motif tags, section energy or tension, track roles, or tension metadata. SMF has
  no standard event for any of them.
- A mode other than major or minor. The key signature meta event (FF 59) holds sharps/flats and a major/minor flag.

Can be stored, if a writer chooses to:
- Any of the above as text (FF 01), marker (FF 06) or sequencer-specific (FF 7F) meta events, or in a sidecar file.
  MidiGenesis V3 already does this for the exact key ("mg:key" text event, `src/midi/smf.cpp:369`, `:260`).
- Overlapping same-key notes without pairing loss, by moving one note to another track or channel.

What MidiGenesis does (rev12 table; `src/midi/smf.cpp:287-311`, `:424`): export V2 and later shorten the earlier
note to end one tick before the later one starts, and push the later start when needed. The decompiler at the
pinned build dropped such notes with a counted warning (MG-665 later moved them to overflow lanes). Section markers
and track names are written. Chord map, motifs, planned energy and tension, roles and tension metadata are not.

## 2. Fixes

### Fix 1 (applied in 1cb810f3d; verified, no change)

- File: docs/lab/paper/manuscript.md, Section 5.5, line 521
- Anchor: "The engines emit same-pitch overlapping notes on"
- Old: `one track, which MIDI cannot represent, in 22 of 24 generated projects:`
- New (current): `one track, which a standard MIDI file cannot pair unambiguously (a note-off does not say which same-key note it ends), in 22 of 24 generated projects:`
- Reason: SMF can store both note-ons. It cannot say which one a note-off ends. True per section 1.

### Fix 2 (applied in 1cb810f3d; verified, no change)

- File: docs/lab/paper/manuscript.md, Appendix G.5, lines 2025-2027
- Anchor: "The main X5 finding is an engine defect that the roundtrip exposed."
- Old: `one track, which MIDI cannot represent. They did so`
- New (current): `one track. A standard MIDI file cannot pair such notes unambiguously, because a note-off does not say which same-key note it ends. They did so`
- Reason: as Fix 1.

### Fix 3 (applied in 1cb810f3d; verified, no change)

- File: docs/lab/paper/manuscript.md, Appendix G.5 "What is lost", lines 2042-2044
- Anchor: "All 2,521 lost events overlap another note of the same pitch"
- Old: `the decompiler drops same-pitch overlapping notes, which MIDI cannot represent. In`
- New (current): `the decompiler drops same-pitch overlapping notes, whose note-offs a standard MIDI file cannot pair unambiguously. In`
- Reason: as Fix 1. The drop is the decompiler's choice; the file only makes the pairing ambiguous.

Other overlap sentences (lines 28, 88, 272, 1618, 1741, 2610) say what the tools do and make no format claim. No
change.

### Fix 4 (open; proposed)

- File: docs/lab/paper/manuscript.md, Section 3.8, lines 339-342
- Anchor: "MIDI export rewrites same-pitch overlaps without a count."
- Old: `A standard MIDI file also drops plan fields: the chord map, motif records and note motif tags, planned section energy and tension, and planned-tension metadata are not written, so re-import leaves them empty or at defaults (energy and tension 0.5), and track roles are guessed from the GM program and channel.`
- New: `MIDI export also drops plan fields. A standard MIDI file has no event type for them, and our writer does not store them in text or sequencer-specific meta events or a sidecar file: the chord map, motif records and note motif tags, planned section energy and tension, and planned-tension metadata are not written, so re-import leaves them empty or at defaults (energy and tension 0.5), and track roles are guessed from the GM program and channel.`
- Reason: the old sentence says the format drops the fields. The format has no standard event for them, but meta
  events or a sidecar could hold them, as V3 already does for the key. The loss is the writer's choice. This is the
  same over-broad pattern that finding 84 flagged for overlaps.

### Fix 5 (open; proposed)

- File: docs/lab/paper/evidence/literature/C17.json, reasons[id=C17-R1].must_answer, line 493 (`response`)
- Anchor: finding "cherry_picking: drift evidence is pre-2022 or small models"
- Old: `Conceded; the reason is scoped to the 2018-2021 models tested, and newer unplanned systems (Museformer, NotaGen, ChatMusician) are named as alternatives.`
- New: `Conceded; the reason is scoped to the models tested in studies published 2018-2023, and newer unplanned systems (Museformer, NotaGen, ChatMusician) are named as alternatives.`
- Also add one wording_log entry: `2026-12-09 REV-17 leftover (research-review-audit/rev17-leftover-fixes.md, fix 5; response kept the pre-REV-02 span): reasons[C17-R1] must_answer response was: 'scoped to the 2018-2021 models tested'; now: 'scoped to the models tested in studies published 2018-2023'`
- Reason: 1cb810f3d aligned the claim, R1 text, entailment and argument note on 2018-2023, but missed this record.
  Rerun `docs/lab/paper/tools/integrate.py` afterwards if the outline or registers copy this field.

### C17 year range check (verified, no further change)

Counted C17-R1 links before 2024, with publication years from C17.json:

| Work | Year in C17.json |
|---|---|
| StructureNet (doi:10.5281/zenodo.1492519, ISMIR) | 2018 |
| Jazz Transformer (doi:10.5281/zenodo.4245389, ISMIR) | 2020 |
| Dai, Yu and Dannenberg (arxiv:2209.00182) | 2022 |
| Theme Transformer (doi:10.1109/tmm.2022.3161851, IEEE TMM; arXiv 2021) | 2023 |

The fifth counted link, Aria-Structure (arxiv:2612.00553), is 2026 and is cited as the recent case. Links marked
counted false (de Berardinis 2022, Model Criticism 2022, M6(GPT)3 2025) do not set the range. So "studies published
2018-2023" is correct, as now written in C17.json lines 4, 9, 219 and 464, assertionoutline.md lines 873 and 878,
argument-nodes/C17.md line 3 and evidence-register.json line 16271. "2018-2021" (old claim) was wrong because it
left out Dai et al. 2022 and the 2023 Theme Transformer paper. "2018-2022" (old R1) left out the latter.

Kept as history, no change: wording_log entries, redteam-C17.json, review-round4-C17.json,
review-round15-mir.json, archive/review-wave1/mir.* and the RP-179 finding text at C17.json line 534.

## 3. Still open

- Fixes 4 and 5 wait for the manuscript owner and a C17.json edit pass.
- Read RP-001 itself once the owner adds it (S085), and confirm section 1 against it.
- The REV-17 rerun after the rewrite stays open (rev18-reconciliation.md item 7).
