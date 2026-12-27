# Contract: export lines of a limited value

Under the file's header `export_report: <file> items=<N>` (N counts rewrites, key approximations and limited values):

- `midi_value_limited: track 2 'GTR': controller 7 200 at tick 0 (1.1.0) written as 127`
- `midi_value_limited: track 2 'GTR': program 130 at tick 240 (1.1.240) written as 127`
- `midi_value_limited: track 2 'GTR': pitch bend 9000 at tick 480 (1.2.0) written as 8191`
- `midi_value_limited: track 2 'GTR': channel pressure 300 at tick 480 (1.2.0) written as 127`
- `midi_value_limited: track 1 'Keys': note 7 key 60 velocity 200 at tick 0 (1.1.0) written as 127`
- `midi_value_limited: track 1 'Keys': note 7 key 130 at tick 0 (1.1.0) written as 127` (the key itself)
- after 100 lines: `midi_value_limited: 42 more values limited`
- `export_drop: value_limited=<count>`

`midigenesis pipeline --out`, `preview --out`, `additive-compare --out`, `recipes compose --out` and `seam-preview --out` print the
same block (FR-007) on the error output, one block per file; their standard output is unchanged. The studio's generator browser
shows the block in its message, below "Exported the preview to ...".

A valid song prints none of these, and its header and counts are as today.
