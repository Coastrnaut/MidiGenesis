# Research: Translation fidelity test set

## R1. Where the comparison sees the file
- **Decision**: parse both files with `mg::midi::readSmf` into absolute-tick events per chunk, and compare event sets, never bytes.
- **Rationale**: running status, delta encoding and end-of-track position vanish at parse time. Note-on velocity 0 is turned into a note-off. Events are gathered across chunks and sorted by a total key, so in-tick order, SMF format and chunk order also vanish. These are the normalisations of amendment 1.
- **Alternatives**: a byte diff, which reports every normalisation as loss; rejected.

## R2. PPQ
- **Decision**: rescale the target file's ticks to the source PPQ as tick * srcPPQ / dstPPQ. A time with a non-zero remainder is "off grid" and counts as a change (category 7 or 8).
- **Rationale**: this is definition section 2, and it makes an exact PPQ change a normalisation.

## R3. Parts
- **Decision**: a part is (channel, program at the first note, drum flag = channel 9). Notes are paired by stacking note-ons and note-offs per (chunk, channel, pitch) in source order, so a same-pitch overlap is kept as written.
- **Alternatives**: matching parts by track name; rejected, because the definition says names are reported only.

## R4. Category order (first applicable wins)
Per file, a parse failure is 1 and a refusal is 2. Then, per matched part, the notes common to both sides are removed and the remainders are classified in the frozen order:
- 5, merged or split: a pitch whose remaining notes differ in number on the two sides but sound for the same total time.
- 6-9, one changed field: the remaining notes are paired by three equal fields with the fourth different. Pitch (6), then onset (7), then duration (8), then velocity (9).
- 3 or 4, dropped or added: what none of 5-9 explains. These two categories describe an unexplained difference, so they are applied last; checking them first would swallow every change.

A part present on only one side is category 10 when the other side has a part with identical notes under another (channel, program, drum flag). Otherwise its notes are dropped (3) or added (4). After the notes come tempo (11), time signature (12), key signature (13), controllers, bend, aftertouch and late program changes (14), text, lyric and marker events (15), and sysex or other meta events (16). Each difference is counted once.

## R5. Lossless verdict
- **Decision**: a file is lossless when categories 1-12 are all zero. These cover the note, track and meta levels the definition requires. Categories 13-15 are reported only, by the definition. Category 16 (sysex and other meta) is reported with its description and is outside the three required levels.
- **Default values**: a file with no tempo event at tick 0 reads as 500,000 µs per quarter at tick 0, and one with no time signature at tick 0 reads as 4/4 at tick 0 (SMF defaults). Writing the default explicitly is therefore not a change.

## R6. Wilson bound
- **Decision**: the 95% Wilson score lower bound with z = 1.959963984540054, printed to 6 decimals.

## R7. Product conversion
- **Decision**: chart → MIDI runs `midigenesis midi-export CHART --dialect D --out OUT.mid` with the recorded binary, through `mg::platform::runCommand`. A non-zero exit is category 2, with its stated reason taken from the first stderr line, which is the product's own refusal text. MIDI → chart: no product importer exists, so the stage records category 2 `no_midi_to_mgchart_importer`.
- **Alternatives**: linking the exporter into mg_evidence directly. Rejected, because the CLI path is the product path being measured.

## R8. Set B draw
- **Decision**: read corpus.tsv. Keep rows with fold 0 per source column value (lakh, giga). Sort them by sha256("fidelity-v1:" + lowercase file sha256 hex), ascending, and take 200 per source. Refuse when a source has fewer than 200 such rows.

## R9. Chart 1 versus chart 2 (set A)
- **Decision**: once the round trip completes, both charts are compiled with the member's dialect by the product's chart compiler. The two results are compared with the same comparator (sorted notes per track, plus the meta levels), and the counts are added to the row.
- **Failures**: a chart 1 that does not compile is category 1. A chart 2 that does not compile is category 2, reason `chart2_does_not_compile`.
