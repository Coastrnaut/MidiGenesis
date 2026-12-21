# Q1-Q8 oracle (MG-2134)

Author: engineering agent, slot 3 (both implementations have the same author; see Limits)
Date: 2026-12-21
Sources read: design v6.9 §4, §6 and §6.1, b98 part 4 §4, b87 v4 §5.2 and §5.3 (all at commit b8eba8be91, folder
docs/lab/research-review-audit/agents-1210b); the Standard MIDI File 1.0 structure; tests/oracles/fileformat/smf.h
Not read: the product's MIDI reader, writer and validators

`frozen-rules.md` holds design v6.9 §6.1 and the onset rule of §4 word for word, from
`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.9.md` at commit b8eba8be91. The test checks its hash.
Nothing in this file adds a rule.

## Song folder

| File | Content |
|---|---|
| `export/` | the exported file, exactly one |
| `log.tsv` | one line per event: number from 1, event, request. Events: `start`, `sent`, `answered`, `uncertain`, `resolved`, `ceiling_stop`, `halt`, `end` |
| `receipt.tsv` | `log_sha256`, `log_lines`, `export_sha256` |
| `table.tsv` | the sealed song table: `bpm`, `conductor` (track index), `expected_meta` (type numbers or `none`), `role` (name, track index, channel 1-16, lowest and highest pitch), `drums` (name, track index, channel), `drum_note`, `section` (name, first and last bar), `required` (section, role) |

A table that leaves something out is refused: the design gives these values to the sealed table, not to the checker.

## How the text is read

| Text | Reading |
|---|---|
| Q1 "no unresolved uncertain request" | every `uncertain` request has a later `resolved` line. A log whose numbers do not run 1, 2, 3, whose last line is cut or whose hash or line count differs from the receipt fails |
| Q2 "exactly one export" | the number of files in `export/`. With two files, Q3-Q8 judge the one with the recorded hash |
| Q3 "malformed events fail" | a file that cannot be read gives 0 for Q3 to Q8, because the later rows need a readable file |
| Q3 "unexpected meta events" | types other than tempo, time signature, key signature, marker, end of track (the design names them) and those in `expected_meta`. The design has no list, so research must confirm it before a run of record |
| Q3 "on before off is read as the abutting pair" | the note-off ends the note that began at an earlier tick. With no such note there is no pair, and the start and end at one tick are a zero-length note (Q8) |
| Q4 "any other time signature fails" | also a later 4/4 (b98 part 4: "any other time signature event fails") |
| Q6 "conductor track only tempo/meter" | any other event but end of track fails (b98 part 4: "anything else fails"), a track name included |
| Q8 "velocity 1-127" | a file cannot hold another start: velocity 0 is an end |

## Limits

- Q1 rests on driver receipts and hashes: independence limited.
- `first.cpp` uses the MG-1037 reader and `second.cpp` has its own. They share the data types in `q18.h` and the table
  reader, no judging code. One author wrote both, so a wrong reading of the text could be in both.
