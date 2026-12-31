# MG-4724 smoke check (T025-T026; one-off, not a committed test, not evidence for program_v2)

None of the 183 files holds a program change (0 program change events in all 183, counted from the raw track bytes), so
program_v2 has nothing to read in them: this is a smoke check that the new reading changes nothing else, nothing more.

- List: C:/GIT/MidiGenesis-tmp/research-r/R261/r261-songs.tsv, read in place, SHA-256
  `bb5ad893c4be0a1cddd3b7c87aa587abfb53305eec197946c7d901dcc49fe9b3`.
- Commit of the code: f24a4892a9 (product change dd8d246337 plus the command-line option); outputs in
  C:/GIT/MidiGenesis-tmp/mg4724-regression/f24a4892a9/ (the lead's brief names this folder in place of tasks.md's
  `mg4724-smoke`).
- Binaries (Release, Ninja): midigenesis.exe `dd907d502e1d9e61138f3c6f3b4caea0a616384a5e6df9cb475d1cc6d68837ab`,
  midigenesis_ws.exe `40bf5ddca482c9b97cd019a688139a8afb3115425db215a6298b85194c602217`.
- Roles: from the import itself (`midigenesis_ws import SONG --into DIR --role-reading R`, then `midigenesis_ws export DIR
  --format json`; each part's name, role, program and channel from the exported song). Metrics: `midigenesis analyze --all
  --role-reading R SONG` (the `metrics` and `songMetrics` objects, value and unknown flag).
- Combined output SHA-256 (per song: exit codes, parts, metrics, the analyze notes): program_v1
  `b03c557d03fd026d5f8c78be79603c9994e58ff7f3d25beab7c594858de3d06a`, program_v2
  `1b1a055442f5ec1b3e296ad271b6e73393157ca06a412146acec3b3785f52a60` (they differ only by the note below).

| Count | Value |
|---|---|
| songs | 183 |
| parts | 3,984 |
| parts whose import role, program or channel differs | 0 |
| metric values that differ | 0 |
| name-decided role changes (a name giving a role other than drums under the MG-4177 rule) | 0 (failure if above 0) |
| commands that did not exit 0 | 0 |
| songs whose analyze notes differ | 169 |

Difference list: one kind only. In 169 songs the register guess took a part under both readings, and its note reads
today's text under program_v1 and the contract's program_v2 text under program_v2 (the same track each time). Nothing
else differs.
