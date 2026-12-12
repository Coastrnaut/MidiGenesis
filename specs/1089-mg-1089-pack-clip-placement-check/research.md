# Research: Pack and clip placement check

## R1 Program home
- Decision: independent oracle-family program `mg_oracle_daw_pack` registered with `mg_add_oracle_target` from
  `tests/daw/CMakeLists.txt`.
- Rationale: the plan entry gives this feature only `tests/daw/`; an oracle target may use the oracle SMF and JSON
  readers and is covered by governance.oracle_independence (never links product code).
- Alternatives: a `mg_repo_check` subcommand (tools/repo_check is MG-1088's file and a later tool feature's home);
  extending `daw-reaper-reports` (pack runs have no inputs/manifest.json per file).

## R2 Report shape for packs
- Decision: MG-1088 schema 2 report plus top-level `pack: true` and per item `source` (pack-relative path, forward
  slashes), `position_qn`, `end_qn`.
- Rationale: reuses the exact note list; `source` is what the host script knows when it inserts each file.

## R3 Trim policy
- Decision: shortening is `info` (host normalization recorded), lengthening and wrong start are `DIFFER`.
- Rationale: master plan 3.5 "Host may trim item tails ... manifest ... retain intended origin and length" and "report
  trim".

## R4 Duplicate conductor detection
- Decision: count markers per declared change; exactly one each, and no marker at an undeclared position.
- Rationale: importing several files that each carry the conductor can duplicate markers at the same positions.

## R5 Fixture
- Song `pack_song.mid`: the MG-1088 odd-meter conductor (120 BPM 7/8, 100 BPM at 1680, 4/4 at 3360, end 5280),
  Keys as in MG-1088, Bass without its first note (silent first bar): (1680,3360,43,90) (3360,4800,40,80)
  (4800,5280,36,85).
- Stems: conductor + one track each (Keys, Bass), product layout `stems/NN-<name>.mid`.
- Clip `Outro`: start bar 3 (start_tick 3360), 1 bar, length 1920; files `clips/outro/01-Keys.mid` (local notes
  (0,480,67,80) (480,960,69,70) (960,1440,60,60)) and `clips/outro/02-Bass.mid` ((0,1440,40,80) (1440,1920,36,85)),
  each with a conductor of 100 BPM 4/4 at 0 and end of track 1920.
- MIDI written once by a throwaway script outside the repository and checked with `mg_oracle_smf --tuples`.
