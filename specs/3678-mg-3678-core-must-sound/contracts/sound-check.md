# Contract: `studio sound check` (mg.sound.check/1)

```
midigenesis_studio_core studio sound check CANDIDATE.mid [CHAIN.mid ...] [--parent FILE] [--original FILE]
    [--keymap FILE] [--proven FILE] [--report-only] [--enforce] --json
```

- Reads only. No provider, no network, no file written.
- Relative mode (with --parent): `silent` = decision 140 against parent and O (O identity carried along the CHAIN files
  given after the candidate: O first, then the steps up to but not including the parent, in real parent-chain order;
  chain files need --parent and --original), `lengths` = decision 141 against --original (or the parent when no original).
- Absolute mode (no --parent): each note's own key state per lane.
- `status`: `pending` without --keymap (`reason: "no keymap"`) or with needs_probe / needs_review / needs_length_probe
  codes; `fail` with silent_new codes; else `pass`. Never `pass` without a keymap.
- `--proven FILE`: a JSON array of cells (track, key, velocity, cc7, cc11, gate_ticks optional) proven audible.
- Output also carries `outcome` (= status), `mode`, `keymap_sources`, `report_only` and, without a key map,
  `reason: "no keymap"`.
- Exits: 0 reported; 2 usage (bad keymap `studio.usage.sound_keymap`, bad --proven or missing candidate
  `studio.usage.sound`); 3 unreadable or non-MIDI input (`studio.io.sound`); 7 refused (`studio.refused.sound`, only with
  --enforce and status fail or pending; the result is printed beside the error).
- accept.py: the silent and length sections carry `source: "product"` and `parity: "match"|"mismatch"` (lengths also
  `keymap_sha256`), and a `sound_check` section {source, command, parity, mismatched, status, keymap_sha256, reason?};
  a mismatch or a missing program gives `inconclusive` with the cause `sound parity mismatch (MG-3678): <fields>`.
  The proven cells passed to the product are exactly the ones the oracle used (the key receipts of its
  `studio audibility check --keys` run and the gate receipts of the length check).
- Factory post-step: `--keymap FILE`, `--require-sound`; record `sound` {status, keymap_sha256, silent, unknown, lanes};
  held codes `factory.sound_silent` (a silent note) and `factory.sound_pending` (with --require-sound, when the status is
  pending: no key map, no MIDI built, or notes on unknown keys). The `scores` step event's data carries the same `sound`.
