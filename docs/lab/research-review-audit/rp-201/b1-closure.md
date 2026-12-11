# RP-201: B1 study-method closure table (CR-15)

Doc-only research record, 2026-12-10 (EST). Spec: `specs/rp-201-b1-study-method-closure/`. Source of the five items:
steer.md §8 (844e3741f). B1 closes only when all five rows are CLOSED: a committed file with its sha256 and a PASS by a
non-writer reviewer (not the writer of the item, of MG-1079 003 or of MG-1152). The table writer (RP-201 feature agent)
records no PASS. Outcome-blind inputs only.

| # | Item | Evidence (path, commit) | sha256 | Reviewer role | Reviewer | Status | Missing piece |
|---|---|---|---|---|---|---|---|
| 1 | Lead's both-arm F0b-4 synthetic ceiling receipt: G1 <= 4/40 stops in each arm at the same ceiling; denominator (40 initiated paths per arm) and domain (dev-stream briefs, §21 item 1 profile rule) committed before the F0b-4 price receipt | - | - | RT | to be done by a non-writer reviewer | OPEN | MG-1152 receipt; F0b-4 price receipt timestamp; RT review |
| 2 | ST's independent re-run of d* | `docs/lab/research-review-audit/rp-201/st_dstar_exact_output.txt` (commit: at the research lead's commit) | ef395dc741293aaef08e60161eb160878255d75285fa74e9c7fba898483f2e51 | ST (written), RT (review) | RT review: to be done by a non-writer reviewer | OPEN | lemma PASS 120/120 and G1 bound PASS (0.04451 <= 0.046), but the v6.5 §25 literal "<= 0.005 on each of the 120" is 117/120 (b103 sampling error, max z 2.40); needs RP-190's corrected literal (handoff-rp190.md) and an RT review |
| 3 | Same-ceiling mock (GEN G6): same C in both arms, complete mock F16 = 16 of 16 windows, zero sends | - | - | RT | to be done by a non-writer reviewer | OPEN | MG-1147 receipt; RT review |
| 4 | Decision-table hash: H1 = sha256 of the design file [line 1 .. "## Appendix Z") at the H1 commit, 0 OWED or non-literal cells, logged before the F0b-4 price receipt | - | - | RT, PM | to be done by a non-writer reviewer | OPEN | RP-190 H1 lock (after RP-196 PASS); F0b-4 receipt timestamp |
| 5 | Owner floor record (decision 1): floor 2026-12-10 14:58 EST, committed before the F0b-4 receipt | - | - | RT | to be done by a non-writer reviewer | OPEN | RP-191 record committed (its sha256); F0b-4 receipt timestamp |

Closed 0 of 5.

## Review log

One dated line per status change (EST): item, old, new, reviewer, sha256.

- (none yet)
