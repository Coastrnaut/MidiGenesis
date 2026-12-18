# Research: MG-3685

## R1 Which kit
- Decision: full4 (REBUILD-KIT.md "session-2 kit full4L"; NOTES "album-1 candidate" kit version
  arrangement-only-2-full4-f1cd3a07a4, var-full4.json 835f083f… matches the pinned hash).
- Alternatives: full5 (lane 18 Ruby) was a later candidate not in the rebuild recipe; it would get its own map.

## R2 Records per lane
- Stand-in synth lanes kept in full4 (07, 10, 11, 19, 20, 21, 25, 26): sounding keys = calibration.json keys ∪
  calibration-more keys; probed = the min..max written range calibrate.py rendered (wanted.json) ∪ the more keys;
  triggers = written + kit.py shift. Full.py's calibration() keeps exactly these lanes for the full kit.
- Kontakt lanes (09, 12-18, 22, 23): full.py RANGE in trigger space with var-full4 shifts; Storm measured 44-104 with 47
  silent (ranges [44,46],[48,104], probed [44,104]); the others measured as a single range (probed = range).
- 17/18: per-song lead octave 0/-12 (lead-octave.json) changes the trigger; ok only where both land in the used range
  48..104 -> triggers 60..104, probed the same (everything else unknown).
- Unmapped: 01-05 (Studio Drummer; no key calibration for it), 06 and 08 (sample tables, configuration not
  measurement), 24 (Noire, "at the key" with no range).
- Alternatives: map drums from kit.py's sample tables (rejected: configuration, not a calibration record).

## R3 Carrying the map
- Decision: manifest kind `kit.keymap`, embed, routed to the MG-3654 embedded text table; looked up by id
  `kit.keymap.industrial-full4`; parsed with readKeymap so the hash is the same canonical fingerprint as for a file.

## R4 accept.py
- Decision: `--keymap-profile industrial` resolves the manifest row's path, checks sha256, then behaves as `--keymap`
  with that file; exclusive with `--keymap`.
