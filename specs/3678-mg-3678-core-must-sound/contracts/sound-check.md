# Contract: `studio sound check` (mg.sound.check/1)

```
midigenesis_studio_core studio sound check CANDIDATE.mid [--parent FILE] [--original FILE] [--chain FILE ...]
    [--keymap FILE] [--proven FILE] [--report-only] [--enforce] --json
```

- Reads only. No provider, no network, no file written.
- Relative mode (with --parent): `silent` = decision 140 against parent and O (O identity carried along --chain files,
  O first, in parent-chain order), `lengths` = decision 141 against --original (or the parent when no original).
- Absolute mode (no --parent): each note's own key state per lane.
- `status`: `pending` without --keymap (`reason: "no keymap"`) or with needs_probe / needs_review / needs_length_probe
  codes; `fail` with silent_new codes; else `pass`. Never `pass` without a keymap.
- `--proven FILE`: a JSON array of cells (track, key, velocity, cc7, cc11, gate_ticks optional) proven audible.
- Exits: 0 reported; 2 usage (bad keymap, missing candidate); 3 unreadable or non-MIDI input; 7 refused (only with
  --enforce and status fail or pending).
- accept.py: writes the product sections with `source: "product"`, `keymap_sha256` and `parity: "match"|"mismatch"`;
  mismatch or a missing program gives `inconclusive` with the cause `sound parity mismatch`.
- Factory post-step: `--keymap FILE`, `--require-sound`; record `sound` {status, keymap_sha256, silent, unknown, lanes};
  held codes `factory.sound_silent`, `factory.sound_pending` (with --require-sound), `factory.sound_unknown` is pending.
