# Data model: MG-3685

## Industrial keymap (resources/kit/keymaps/industrial-full4.json), mg.kit.keymap/1
- schema, note, lanes, sources (the four fields the oracle allows).
- lanes: 18 entries keyed by the exact track name ("07 Metal hits" ... "26 Risers and reverse effects"), each
  {shift (-127..127), ranges [[lo, hi]] (0..127, lo <= hi), probed [[lo, hi]]}.
- sources: kit, kit_version, calibration, calibration_more, probed_keys, kontakt_ranges, variant (each {file,
  made_by?, sha256}), lanes {track name: [source ids]}.

## Keymap profile
- name `industrial` -> manifest id `kit.keymap.industrial-full4`. Unknown name: error `sound.keymap_profile`.
