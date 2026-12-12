# NE5' Q10 fixtures (MG-1149)

What this is: the lineage and receipt fixtures of the independent NE5 endpoint.
How to run it: nothing to run here; the test `ne5.lineage_receipts` reads them (run with `ctest --preset
windows-msvc-release`).

Used by the CTest `ne5.lineage_receipts` (`../Q10LineageReceipts.cmake`) and by the `mg_oracle_ne5` subcommands
`freeze`, `q10`, `set` and `check` (specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors/contracts).

| Folder or file | Holds |
|---|---|
| `inputs/` | byte copies of q10-rule-v2.md and q10-cases-v2.md (research/paper 430ab711d) and `SOURCE.md` with their sha256 |
| `cases/<Q10-ID>/` | one case directory per song row of q10-cases-v2.md (45): records, `answers/`, `hex/song.hex` and `song.mid` |
| `sets/<Q10-Pxx or Q10-Sxx>.set` | pilot (5) and sensitivity (4) dry runs: `cell <cell_id> <arm> <case> <role> <other failing checks>` |
| `expected.tsv` | the expected Q10, cause and flags per song row, verdict per pilot set, membership per sensitivity set, transcribed by hand from q10-cases-v2.md; its header pins that file's sha256 |
| `planted/expected-x02-swap.tsv` | Q10-X02: expected.tsv with the causes of Q10-R7-6d and Q10-R7-3a swapped; `check` must report 2 mismatches |
| `manifest.sha256` | sha256 of every file under `cases/` and `sets/` |

The whole folder is checked out byte for byte (`-text` in .gitattributes): answer bytes, record hashes and the input
copies are compared by sha256.

## Adding a case

1. Make the case directory to contracts/q10-input-records.md: `song.json`, `ne5-song.json`, `run.json`, the JSON Lines
   records, `answers/<w>.txt` with their sha256 in `answers.jsonl` and `wire.jsonl`, and `hex/song.hex` typed by hand.
2. Derive `song.mid` with `mg_oracle_smf --hex2mid hex/song.hex song.mid` and add every new file's sha256 to
   `manifest.sha256`.
3. Write the expected row in `expected.tsv` by hand from the case file, never from a checker run.

## Operating rules

- No run during a quiet window (the marker `.claude/worktrees/build-tokens/quiet-window` in the main checkout).
- No run on study core or extension cells before their last end record (design v6.9 §11); this feature runs on these
  fixtures only. The checker refuses any path with a `MidiGenesis-out` or `r6-holdout` component.
- Per-arm counts are written only to set reports, never to the console (Q sealing).
- The oracle-independence reviewer (RT), not the writer, recomputes the expected values before any F0 row 10 `PASS`.
  Open item for RT and research: the Q10-X04 flags (see the comment in expected.tsv).
