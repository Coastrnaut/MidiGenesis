# Contract: edit gates onset_shift and note_count (MG-3716 amendment of MG-3715's target contract)

Commands and schemas are unchanged: `midigenesis target check V1 V4 --rules R [--genre G] [--json] [--out F]` and the
callable `editGates(parent, child, rules, inputs)`; reports stay `mg.target.check/1`.

| Gate | Input | Pass when |
|------|-------|-----------|
| onset_shift | per lane, notes of parent and child | every unpaired parent note has no unpaired child note of the same pitch within one bar after pairing by onset (FR-001, FR-002) |
| note_count | per lane and parent section | \|child count - parent count\| <= share x parent count + slack, both counted in the parent's sections with the half-tolerance window (FR-003..FR-005) |

Exit codes unchanged (0 PASS, 5 not yet, others refusals).
