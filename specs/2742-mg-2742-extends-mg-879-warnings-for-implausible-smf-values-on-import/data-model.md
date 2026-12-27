# Data model: MG-2742

- **ReadLimits.acceptMissingEot** (bool, default false): keep a track chunk read to its declared end without error and
  without End Of Track.
- **SmfFile.tracksWithoutEot** (list of 0-based file track indexes, set by readSmf, never written): the kept chunks.
- **ImportWarning `import.missing_eot`**: track = file track (0-based), tick = last event tick of that track, value empty,
  message `track <N> has no End Of Track; its chunk was read to its end at tick <T>`.
- **OpenOptions.acceptMissingEot / noteDefaults** (bool, default false): set by `midigenesis_ws import` only.
- **Open note `import.defaults_assumed`**: message `the file sets no <list> at tick 0; the import assumed <values>`; list
  order tempo, time signature, key signature; values `120 qpm`, `4/4`, `no key`. At most one per import.
- Unchanged: the imported Composition, the export bytes, every other warning.
