# b105 part 1: v6.6 change list (design v6.5 -> v6.6; registration b143 v2 -> b151 v3)
Doc-only, 2026-12-10 (EST), outcome-blind. Source of every item: `agents-1210b/b145-v6.5-closure-check.md` (ids F2, F7,
b141-4 PARTIAL and A1-A15), `b136-h1-literals.md` (18:19 block; L6 confirmed 18:23 EST, relayed by the research lead)
and `b149-effort-vs-U.md`. Numbers recomputed with `python -I`, exact integers. "Stricter" marks a choice between two readings.

| Id | Fix | Section (design v6.6; reg = b151) |
|---|---|---|
| F2 (PARTIAL) | Stale "open past T_b halts" removed: a check open past t_last + L_bill + T_b starts a billing pause, a pause past T_pause is a study-level halt; §25 fixture text matches | §21 item 3, §25 Money; reg §5 F3 |
| F7 (PARTIAL) | Closed through A1 (literals placed), A2 (byte rule) and A4 (header GM formula removed) | header, §23, §23a, App. Z |
| b141-4 / b145-P4 (PARTIAL) | Every line with "16U_dev" now also carries "2sU_dev" or "s = 8"; round-3 test reads ">= 2sU_dev of D"; 0 lines without (self-check) | header, §13, §13.2; reg §5, §6 |
| A1 | L2, L3, L6 owner literals (18:19) placed verbatim as §23 rows, legacy bullets and §23a cells; L6 18:23 confirmation added; ⟨LOCK⟩ list extended by model id, statistics reviewer session id, custodian session id. Stricter: "the freeze" = H1 (not H2); "its hash" = both H1 and H2 hashes published before the first paid pilot send (publication still approved separately, else no pilot); the L2 reviewer is ST and excludes the b113/b126 ST note writers; custodian session id fixed at H1 | §9 row 1, §22, §23, §23a, §23b, §25 Timing; reg §1, §2, §3, §12, §13 |
| A2 | Byte rule: git blob via `git cat-file blob`, LF, 0 CR bytes, exactly one heading line, bytes from 0 to the first byte of "## Appendix Z (not hashed)" exclusive (ends with the blank line's LF; nothing added or removed); one exact log string; same full path in design and registration; explicit lock block; `.gitattributes` recommendation for engineering in App. Z | §23a, §25 Guards, App. Z; reg §6 step 2, §12 |
| A3 | As F2 | §21 item 3, §25 Money |
| A4 | Header rewritten: no g_max formula, no option figures; v6.4/v6.5 header history moved to App. Z; §14 pointer no longer names the not-chosen figures | header, §14, App. Z |
| A5 | V is a sub-pot summed into the pilot pot's S, H, R; V retained (block end releases nothing), so the pilot start test enforces 16U + V <= 40,000,000 itself (35,000,000 free max; 14,310,352 idle at the edge). Stricter of "release" vs "never moves": never released. Fixtures added | §13.3, §21 item 3, §23a, §25 Money; reg §5 |
| A6 | V block has no pairs: only its end check; L_bill probes are its first 4 dispatches and its own L_bill is logged before that check closes | §13, §21, §23a, §25 Money; reg §5 |
| A7 | Pacing receipt evaluated at C_dev (largest choosable C) before the first dev dispatch and re-evaluated before H2 on the last dev-round headers; either failing = no-go | §11, §21, §23a, §23b, §25 Arm fairness; reg §6, §7 |
| A8 | m17 study-level halt applies from the F0b-4 receipt on (V and dev phases included); kappa and U never recomputed at a new price (was "after H2"); a change before the receipt is simply recorded by it. Stricter reading | §13, §21, §23a, §25 Money; reg §5, §7 |
| A9 | Outage restart rule: >= 24 h since trigger, no open feed incident, start and headroom rules hold, script-logged; not within 168 h = study-level halt | §11, §21, §23a, §25 Guards; reg §7 |
| A10 | Branch (a) read only by the script from a machine-readable status feed named in F0b-5 (void if none). Cancel eligibility: no Q value and no per-arm count of any kind (stricter); GO packet per-arm lines go to owner and custodian only, so the PM stays eligible after the pilot | §11, §21 item 5, §23a, §25 Guards; reg §7 |
| A11 | "Billing pause past T_pause" is its own study-level row (dev: BLOCKED); §13 text says study-level halt | §11, §13, §23a F3; reg §5, §7 |
| A12 | §25 greps run over the "scanned part" (H1 bytes minus §25); banned-word list moved from §23a into §25; ZM check uses explicit needles (1,500,000 exempt as the r = 0 table value); §6 "Started" sentence reworded (0 hits of "started" in §6, §16, §17) | §6, §23a, §25 |
| A13 | Registration no longer lists role names (design names only drums); points to the F16 table | reg §4 |
| A14 | Registration no-go reads "G1 fail at every C tried (<= 2)" | reg §7 |
| A15 | X-draw row of §11 now carries (RD) like the m17 row; registration matches | §11; reg §7 |
| b149-E | Effort medium set explicitly in every request of both arms; adaptive thinking in both arms; F0b-5 documentation receipt confirms or no-go; extraction reads and publishes counts of the profile requests' `effort` field (no filter); L-profile updated; "effort enters no money quantity" note | §9 row 1, §14.1, §16, §21 items 1 and 5, §23a, §25 Arm fairness/Timing; reg §2, §5, §6, §9 |
| b149-ST | Second 120-pair bound: at U_k < U_dev with D held at C_dev, 120 pairs need U_k <= floor((300,000,000 - D)/240); kappa 1: C_dev 1,250,000, U_dev 1,250,144, D 40,004,608, E_avail 259,995,392, bound 1,083,314, largest C_k 1,050,000 (U_k 1,050,144, n_G 120). §14's 1,102,941 (U = U_dev) kept | §14, §25 Money; reg §5 |
| Owner 18:23 | L6 history: "confirmed 2026-12-10 18:23 EST with the G1/dev no-go risk explained (b149)"; option d stands | §23, §23a; reg §13 |

Unchanged numbers (rechecked): edge 1,293,103 (n_G 100; 90 at +1); 120-pair edge at U_dev 1,102,941; D 41,379,296 and
E_avail 258,620,704 at the edge; U <= 2,187,500 for 16U + V; idle 14,310,352; g_max 3.32 and 3.90.
