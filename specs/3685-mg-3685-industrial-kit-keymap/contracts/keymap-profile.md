# Contract: keymap profile (MG-3685)

## studio sound check
`studio sound check CANDIDATE.mid [...] [--keymap KIT.json | --keymap-profile industrial] ...`
- `--keymap-profile` (param keymap_profile, enum ["industrial"]); both options -> studio usage error (exit 2);
  unknown profile -> exit 2 (catalog enum) / `sound.keymap_profile` from the core.
- Output unchanged in form; `keymap_sha256` is the embedded map's fingerprint and the result gains
  `keymap_profile: "industrial"` only when the profile was used.

## accept.py
`--keymap-profile industrial`: exclusive with `--keymap`; loads resources/kit/keymaps/industrial-full4.json after a
manifest sha256 check (stale -> usage error exit 2 naming the map); behaves as `--keymap FILE` afterwards.

## Manifest
row id `kit.keymap.industrial-full4`, kind `kit.keymap`, path `resources/kit/keymaps/industrial-full4.json`, consumer
mg_core, mode embed.
