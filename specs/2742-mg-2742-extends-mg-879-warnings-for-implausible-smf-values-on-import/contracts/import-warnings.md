# Contract: MG-2742 import warning lines

## Legacy `midigenesis` commands reading a MIDI file through the shared loader (standard error)
- plausibility codes (MG-879): `warning <code> at track <N> tick <T>: value <V>; <message>`
- other codes: `warning [<code>] <message>`
- open notes: unchanged `note: <message>`
- standard output and written files: unchanged.

## `midigenesis_ws import` (text after `warning: `, `--json` in `warnings`)
- `import.missing_eot xK` (K tracks without End Of Track; aggregated like every non-plausibility code)
- `import.defaults_assumed: the file sets no tempo, time signature and key signature at tick 0; the import assumed 120 qpm, 4/4 and no key`
  (only the absent ones; two are joined by " and ", three by ", " then " and ")

## Every other reader
- a track without End Of Track: refused with `midi.missing_eot` as before.
