# Research: MG-4911

## R1. How a program knows that its open upgraded the song
- **Decision**: the store's record of the safety copy it made in this open. It exists only after an upgrade.
- **Alternatives considered**: comparing the format before and after (a second open), or listing the copies (older ones look the same).

## R2. Where the note is printed
- **Decision**: once in the shared writing open of `midigenesis_ws`, once for the studio commands, once in the tool server.
- **Rationale**: every writing command goes through one of the three; `export --whole-song` and `backup` too.
- **Alternatives considered**: a field in each `--json` answer (some 20 answers would change).

## R3. The version-0 tempo
- **Decision**: leave out `/bpm` and `/ppq` only for a file of version 0 without a `time` part whose value is a number; that is
  exactly when the reader applies them (`src/core/score.cpp`, the change from version 0). A value that is no number is named with
  the replacement the reader uses: 120 BPM, 480 ticks.
- **Alternatives considered**: refusing a text tempo (a file that imports today would no longer).
