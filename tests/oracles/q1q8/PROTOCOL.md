# Q1-Q8 oracle (MG-2134)

Author: engineering agent, slot 3 (both implementations have the same author; see Limits)
Date: 2026-12-21
Sources read: design v6.9 §4, §6 and §6.1, b98 part 4 §4, b87 v4 §5.2 and §5.3 (all at commit b8eba8be91, folder
docs/lab/research-review-audit/agents-1210b); the Standard MIDI File 1.0 structure; tests/oracles/fileformat/smf.h
Ruling: `docs/lab/research-review-audit/agents-1210b/b105/part-1-v7.1-q3-q6-ruling.md` at commit
0786b94713e4c8cfe43e1d1f94cb625c5af3becd (branch research/paper), research, 2026-12-21
Not read: the product's MIDI reader, writer and validators

`frozen-rules.md` holds design v6.9 §6.1 and the onset rule of §4 word for word, from
`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.9.md` at commit b8eba8be91. The test checks its hash.
Research's ruling reads four places of that text (the table below, "ruling"). Where the ruling differs from the text, the
ruling wins. No other rule is added.

## Run it on a song folder

    mg_oracle_q1q8 score <song folder>

It prints one line per row, `Q1 1` or `Q1 0 | reason`, then the reports, then `Q1-Q8 11111111`, the eight verdicts in order.

| Exit code | Meaning |
|---|---|
| 0 | scored; both implementations agree |
| 1 | the run failed |
| 2 | wrong command line |
| 3 | the song table is missing or refused |
| 4 | the implementations differ: no score |

Research holds eight hand-judged cases that the author of the checker has not seen (sha256
281dc69738a941a1a96c57621bafe143fb253652a905f0e3956c4bc46bbc0513). Research runs them on the built checker before any run of
record, and all of them must give the expected result.

## Song folder

| File | Content |
|---|---|
| `export/` | the exported file, exactly one |
| `log.tsv` | one line per event: number from 1, event, request. Events: `start`, `sent`, `answered`, `uncertain`, `resolved`, `ceiling_stop`, `halt`, `end` |
| `receipt.tsv` | `log_sha256`, `log_lines`, `export_sha256` |
| `table.tsv` | the sealed song table: `bpm`, `conductor` (track index), `expected_meta` (types accepted besides the eight below, one number in decimal per line, or `none`), `role` (name, track index, channel 1-16, lowest and highest pitch), `drums` (name, track index, channel), `drum_note`, `section` (name, first and last bar), `required` (section, role) |

A table that leaves something out is refused: the design gives these values to the sealed table, not to the checker.

## How the text is read

| Text | Reading |
|---|---|
| Q1 "no unresolved uncertain request" | every `uncertain` request has a later `resolved` line. A log whose numbers do not run 1, 2, 3, whose last line is cut or whose hash or line count differs from the receipt fails |
| Q2 "exactly one export" | the number of files in `export/`. With two files, Q3-Q8 judge the one with the recorded hash |
| Q3 "malformed events fail" | ruling: a file that cannot be read gives 0 for Q3 to Q8 and the report says "unreadable". Q1 and Q2 are judged on their own |
| Q3 "unexpected meta events" | ruling: text (01), copyright (02), track name (03), marker (06), end of track (2F), tempo (51), time signature (58), key signature (59) and the types in `expected_meta` are expected. Any other type fails |
| Q3 "on before off is read as the abutting pair" | ruling: the note-off ends the note that began at an earlier tick, the earliest one if several are open. With none open, the start and end at one tick are a zero-length note and Q8 fails, drums included. A later note-off with nothing open is an orphan: reported, passes |
| Q4 "any other time signature fails" | also a later 4/4 (b98 part 4: "any other time signature event fails") |
| Q6 "conductor track only tempo/meter" | ruling: the conductor track may hold only the expected meta events of Q3. A note, any other channel event, SysEx or another meta type fails. Names, text and markers are never scored and never used to find a role |
| Q8 "velocity 1-127" | a file cannot hold another start: velocity 0 is an end |

## Limits

- Q1 rests on driver receipts and hashes: independence limited.
- `first.cpp` uses the MG-1037 reader and `second.cpp` has its own. They share the data types in `q18.h` and the table
  reader, no judging code. One author wrote both, so a wrong reading of the text could be in both.
