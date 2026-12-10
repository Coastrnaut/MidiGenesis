# Research: MG-1045

R1. Tuple extraction. Decision: from the product `readSmf` events, pair note-on/off first-in first-out per (track,
channel, key), velocity-0 on as off, scale ticks by `tick*480/division` with a remainder flagged
`ppq_not_integral`, unclosed notes ended at end of track and flagged; channel dropped from the tuple. Rationale:
same rules the oracle states (rev10 S-1) so values agree; written from the SMF rules, not by reading oracle code.

R2. Multiset arithmetic. Decision: sort tuples and merge with counts (|L ∩ O| = sum of min counts). Rationale: exact,
handles duplicates (G08). The oracle also uses a sorted merge; the spec names this (rev10 S-2 R2).

R3. E and acceptable. Decision: R_scope = failing scope checks; E = D_lock + (N_scope if R_scope > 0) with an output,
E_max without; acceptable = output and D_lock = 0 and R_scope = 0 (spec FR-002). All S-2 rows hold under it (G18 0;
G19 10; G02+G18 2; G17/G20 50). The REV-14 draft text (`rev14-new-study-protocol-draft.md:77-114`) is compared at
implement time; a difference goes to research and the hand table decides.

R4. Stats. Decision: `mcnemarExact(b, c)` and `signTest(diffs, "drop")` from experiment_stats.h. Rationale: already
ported and parity-tested (governance.r6_stats_parity); MG-1047 extends, not replaces.

R5. Label order. Decision: `mg.kit.order/1` on [X, Y] with seed = packet seed, index = pair index. Rationale:
recomputable by research.

R6. Leak scan. Decision: collect every arm id, attempt id, seed (decimal), build id and version string from the key;
scan every byte of every file in the listener folder (including the index and answer form) for each string;
case-sensitive and case-insensitive passes; strings under 4 characters (for example a seed of 7) are not
scanned, since neutral names like `pair-07` would hit them, and are listed `not_scannable`. Rationale: AC03 "no label leakage".
