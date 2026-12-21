# Data model

## Added to `mgarchive.json` (both optional)

- `writtenBy`: `system` (`windows-x64`, `linux-x64`, `macos-arm64`, ...), `toolchain` (the nine values of MG-2609)
- `takes[]`: `revision`, `files[]`: `name` (the entry), `events[]`: `kind`, `song`, `file`, `fate`, `reason`

`fate` is `carried` (all there), `changed` (there, but not the same; `reason` says how) or `left_out` (`file` is 0, `song`
is not). `reason` is empty for `carried`.

## Kinds of event

`title`, `parts`, `part_roles`, `notes`, `note_numbers`, `release_speeds`, `articulations`, `tempos`, `metres`, `keys`, `sections`,
`chords`, `sounds` (program choices), `controllers` (controller, bend, pressure), `motifs`, `locks`, `mute_solo`.

## Check

An archive passes when: every file has its recorded size and checksum; each branch's newest version is the one the take index
names; the notes of both files agree with each other and with the kept version except for the rewritten overlaps; every
count of the loss list equals the new count; every version in the archive is in the restored copy with the same music.
