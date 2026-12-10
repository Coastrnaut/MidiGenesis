# Research: MG-1045

R1. Tuple extraction. Decision: from the product `readSmf` events, pair note-on/off first-in first-out per (track,
channel, key), velocity-0 on as off, scale ticks by `tick*480/division` with a remainder flagged
`ppq_not_integral`, unclosed notes ended at end of track and flagged; channel dropped from the tuple. Rationale:
same rules the oracle states (rev10 S-1) so values agree; written from the SMF rules, not by reading oracle code.

R2. Multiset arithmetic. Decision: sort tuples and merge with counts (|L ∩ O| = sum of min counts). Rationale: exact,
handles duplicates (G08). The oracle also uses a sorted merge; the spec names this (rev10 S-2 R2).

R3. E and acceptable. Decision: implement the S-2 table cases literally: intact locks and all scope checks pass → E =
R_scope-based cost 0; failing scope check adds N_scope; D_lock adds per changed locked note; no or corrupt output → E
= E_max. The exact REV-14 formula is taken from `rev14-new-study-protocol-draft.md:77-114` at implement time and the
hand table decides any disagreement (spec Assumptions).

R4. Stats. Decision: `mcnemarExact(b, c)` and `signTest(diffs, "drop")` from experiment_stats.h. Rationale: already
ported and parity-tested (governance.r6_stats_parity); MG-1047 extends, not replaces.

R5. Label order. Decision: `mg.kit.order/1` on [X, Y] with seed = packet seed, index = pair index. Rationale:
recomputable by research.

R6. Leak scan. Decision: collect every arm id, attempt id, seed (decimal), build id and version string from the key;
scan every byte of every file in the listener folder (including the index and answer form) for each string;
case-sensitive and case-insensitive passes. Rationale: AC03 "no label leakage".
