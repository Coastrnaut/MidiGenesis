# Contract: mg_oracle_daw_pack

`mg_oracle_daw_pack PACKDIR REPORT`
- Reads `PACKDIR/stems.json`, the stem and clip files it names, the song file, and `REPORT`; writes nothing.
- Prints, in order: `roles`, `one_origin`, `clip_intervals`, `clip_trim`, `single_conductor` lines as
  `<check> agree` / `<check> DIFFER - <d1>; <d2>` / `<check> info - <i1>`; then `pack placement: checks=5 differ=D info=I`.
- Exit 0: no DIFFER (info allowed); 1: any DIFFER, or "not a schema 2 pack report", or an unreadable file (message
  names it); 2: usage.

Report additions over MG-1088 schema 2: top-level `"pack": true`; per item `"source": "stems/01-Keys.mid"`.

CTest `daw.pack_placement` prints `pack placement: OK (agree + 5 planted + 1 trim info)`.
