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
Per file: 1 parse, then 2 refusal. Then the note level per matched part: count dropped (3), added (4), merged or split (5), pitch (6), onset (7), duration (8), velocity (9). After that come part-level differences (10), then tempo (11), time signature (12), key (13), CC, bend, aftertouch and late program changes (14), text, lyric and marker events (15), and anything else (16). A note difference is classified as follows. First, notes are matched exactly. Unmatched notes are then paired, within the same part, by equal (onset, duration, velocity) with a different pitch (6), then equal (pitch, duration, velocity) with a different onset (7), then equal (pitch, onset, velocity) with a different duration (8), then equal (pitch, onset, duration) with a different velocity (9). Same-pitch remainders whose total sounding span is equal are counted as merged or split (5). What remains is dropped (3) or added (4). A part present in only one file is category 10 when a part with the same notes exists under another key. Otherwise its notes are dropped or added.
- **Rationale**: this is a deterministic and testable reading of "first that applies". Each difference is counted once.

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
- **Decision**: chart 2 exists only after the importer stage. Until then, set A rows record MIDI 1 as produced, and the stage `import` as category 2. The chart comparison (sorted notes per track) is a named comparison step that runs when chart 2 exists.
