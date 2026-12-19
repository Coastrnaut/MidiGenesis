# Data model: MG-1985

- `SectionCadenceHarmony`: `root` (pitch class 0..11, -1 none), `quality` (maj, min, dim, aug, dom7, maj7, min7, hdim7,
  dim7), `startTick`, `bass` (pitch, -1 none), `rootPosition` (bool).
- `SectionCadence`: `index`, `label`, `firstBar`, `lastBar` (0-based), `key` (KeySignature), `keySource`
  (`declared` | `key_change` | `estimated`), `final`, `penultimate` (optional), `top` (highest pitch at the final's
  start, -1 none), `subtype` (`PAC` | `IAC` | `HC` | `DC` | `PC` | `none` | `unknown`), `reason` (`no_change` |
  `silent` | `unlabelled` | `no_key` | "").
- `SectionCadenceReport`: `sections` in section order.
