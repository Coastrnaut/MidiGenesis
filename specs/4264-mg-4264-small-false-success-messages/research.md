# Research: MG-4264

What was read: the report false-success.md of the research review (branch research/paper), the code named in the plan, and the replies of an
older build of main. Each case was repeated by hand, offline, with short synthetic files.

## What the program does today

| Case | Reply today |
|---|---|
| `chart-import` of a file with one track more than its header counts | exit 0, `losses` is empty |
| `studio album add-track --song`, the same file | exit 0, `added`, `warnings` is empty |
| `song-from-source`, a section lists strings that nobody has, another does not carry the source | exit 0, no note about it |
| `studio song create` with "tuba, violin" | exit 0, `warnings` is empty; `midigenesis_ws compose` lists the words |
| `mgl fill` with both output files | exit 0; the plan file is the old plan, and the reply does not say so |
| `score-check` of a score that lists a part without music | `not_read=0`; the part is not mentioned |

## Decisions

**D1, names of the left-out tracks.** Decision: the strict reader, which already counts these tracks, also reads their names, and one function
makes the sentence. Rationale: both commands and every other import then say the same. Alternative: read the file a second time with the lenient
reader. Rejected: it repairs other things and gives another count.

**D2, which imports show the names.** Decision: the sentence of the import note gets the names at its end, so its known beginning stays. The
workspace import wrote only the code and a number for it; it now writes the sentence. Alternative: a second message. Rejected: two messages for
one fact.

**D3, other notes of `studio album add-track --song`.** Decision: only the note about left-out tracks and the warnings of a compiled text
(MG-4262) are passed on. Rationale: the other import notes, for example a guessed bass, appear for good files, and their replies must keep their
bytes.

**D4, how a silent listed part is found.** Decision: after the song is made, compare the parts listed for a section with the parts that sound in
it; that table is made already. Alternative: `diagnoseArrangement`. Rejected: it looks only at tracks that exist, so a part that nobody has is not
found, and it leaves out the parts of the source in a section that does not carry it. Its rule stays as it is for its other users.

**D5, unused words.** Decision: call the function of MG-3110 when the plan came from the built-in planner and the request is a text of the
person. Limit, measured: the words of instruments that the program knows but that the style does not play are not listed; see the assumption in
the spec and MG-3857.

**D6, the fill.** Decision: one sentence, field `note`, when files were written and a note changed. The three steps of the fill set the engine,
write the bars and set the engine back, so the plan is the same afterwards. Alternative: write the fill into the plan. Not possible in the plan
language without changing the whole section.

**D7, the part of a score.** Decision: an entry of the new kind `part_missing` under what was not read, without a part number, because the numbers
of the other entries count the parts that have music.
