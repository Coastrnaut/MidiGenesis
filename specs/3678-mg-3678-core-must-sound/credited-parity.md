# MG-3678: parity on the 8 credited steps (local run, SC-002)

Run 2026-12-17 in slot-2 at the implement commit, on Music's private acceptance contracts read in place (no private
file is committed; counts and hashes only). Key map: the F19 r4 map, `mg.kit.keymap/1`, fingerprint
`4724f9f5b6af1bc86bf0a0987b47fa0e2bf890facde4fe36e56c74bf8bb8385e` (file sha256
`f080e14eee787a0bc9d8d3a3c1d6e1135931c005c3c6eb3374e335d45c004e37`). For each step: review_evidence `silent_new` (O carried
along the contract's chain) and `length_check` against `studio sound check` on the same files, compared on every field
by accept.py's `sound_parity`.

| step | final MIDI sha256 (16) | silent_new | unknown_new | unresolved_new | below (141) | exempt one tick | product status | parity |
|---|---|---|---|---|---|---|---|---|
| 057-s005 | b734f6c5dcd2b2d4 | 0 | 0 | 0 | 0 | 159 | pass | match |
| 075-s003 | a79c238a03f11fb7 | 0 | 0 | 0 | 1 | 0 | pending | match |
| 076-s008 | 9442958039ed0262 | 0 | 0 | 0 | 0 | 0 | pass | match |
| 103-s006 | 80ea938ea6d8977e | 0 | 0 | 0 | 0 | 0 | pass | match |
| 133-s018 | e29946d942f211f8 | 0 | 0 | 0 | 0 | 0 | pass | match |
| 137-s025 | c9f09b412c49fb9c | 0 | 0 | 0 | 0 | 0 | pass | match |
| 148-s006 | da8c21e80f36396e | 0 | 0 | 0 | 0 | 0 | pass | match |
| 169-s004 | a538db6b2a8a4acb | 0 | 0 | 0 | 0 | 0 | pass | match |

Result: all 8 match on every field (SC-002). The same comparison over every acceptance contract in that folder that has an
O (227 contracts, including steps with up to 36 newly silent notes, 27 cells and 424 notes below O's lane minimum) also
matched on every field. The decision-141 numbers above are the guard's own counts; whether a step is credited is decided
by accept.py's grandfather list, not by this table.
