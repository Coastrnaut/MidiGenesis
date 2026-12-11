# b105 part 1: v6.7 change list (design v6.6 -> v6.7; registration b151 v3 -> b160 v4)
Doc-only, 2026-12-10 (EST), outcome-blind. Source of every item: `agents-1210b/b158-v6.6-h1-readiness.md` (N1-N7, S1-S6,
r1-r3) and `b136-h1-literals.md` at 1564517e4 (adds the owner's 18:40 EST "Accept all four (Rec.)" for OS-1..OS-4).
No owner literal value, estimand, formula or verified number changed; no number was touched, so none needed recomputing
(the RP-201 tolerance is a new check rule, not a recomputed value).

| Id | Fix | Section (design v6.7; reg = b160) |
|---|---|---|
| N1 | §23 table rebuilt with three columns. Each owner cell is a whole b136 code-block line copied byte for byte by script (16 cells: the 12 17:50/18:03 lines, L2, L3, L6 at 18:19, OS-1..OS-4 at 18:40); research text moved to a "Note:" column; research rows read "none (research row)". New row "L6 confirmation" = `"Keep medium"; confirmed 2026-12-10 18:23 EST`; "Keep medium" with 18:23 also in the §23 preamble and the L6 bullet. §25 Timing OL check restated as an exact whole-cell comparison | §23, §25 Timing; reg §2, §12, §13 |
| S4 / OS-7 | Accepted v4 statistics review restored (b87:85-87): before H1 ST reads the design's counterparts of v4 sections 3-7 (§3-§18, §21); comments and research dispositions committed in the H1 commit, file hash a lock-block field. Annexes F and G do not exist at H1, so ST reads them before H2 (research adaptation, part of OS-7) | §22, §23 L2, §23a, §23b, §25 Timing; reg §1, §6, §12 |
| OS | Owner-sight table OS-1..OS-9 in §23a (OS-8, OS-9 in the next row). Mapping (coordinator's numbering): OS-1 = S1, OS-2 = S2, OS-3 = S3, OS-4 = S5 (owner fallback logged), OS-5 = S5 (custodian session id in the lock block), OS-6 = S6 (F0b-5 effort/thinking no-go), OS-7 = S4. OS-1..OS-4 carry the owner's 18:40 acceptance (one b136 line, §23 row). OS-5..OS-9 are "research-added, owner sight outstanding": H1 is refused until the lock-block fields "OS-5" to "OS-9 owner words" hold whole lines of a named owner-words record, string-checked in §25 Timing | header, §23, §23a, §23b, §25, §26; reg §1-§3, §6, §12, §13 |
| OS-8, OS-9 | Coordinator relay of RP-190 DN-1/DN-2 (checked against steer.md at 844e3741f lines 245 and 250): G2(a) "3 or more of 8 terminal stops" kept, marked OS-8 (differs from steer §8 ">= 2 of 8 ceiling stops"; RT-9 reason: 2+ ends 34% of designs at p 0.10, 3+ 7.5%); G3 0.10 / 5 points / provider clause kept, marked OS-9 (stricter than steer §8's 20% / 10 points, which are minimums). Both research-added, owner sight outstanding; lock-block fields OS-8/OS-9 owner words | §12, §16, §23a; reg §6, §8, §13 |
| RP-201-1 | §25 Guards d* check: abs(dstar_ST - dstar_r12) <= max(0.005, 3 x SE_r12) per row, SE_r12 = b103's Monte Carlo SE at n = 60,000 per row computed by ST from b103's output; lemma 120/120 added (RP-201 handoff option 1: 0.005 alone fails 3 rows on b103 noise, z 2.08-2.40) | §25 Guards |
| RP-202-P5 | Cell stop: "B_ue committed" = settled B_ue plus w_ue of every unsettled (held or uncertain) request of the cell (b98 part 3 relation (c)); held-w_ue fixture | §13 table row C, §21 item 3, §25 Money; reg §5 |
| RP-202-P3 | Journal lock on process death: OS lock ends with the process or lock file stale once its recorded pid is dead; journal replayed before the next check, dispatch or block start; unreadable/inconsistent journal = new §11 study-level row (RD), no send | §11, §13, §25 Money; reg §5, §7 |
| RP-202-F | §21 item 3 fixtures for steer §9 B2 classes disk full, corrupt journal, killed child, counter overflow, each a halt with no send | §21 item 3, §25 Money; reg §5 |
| N2 | Registration no-go "H1 and H2 hashes not published before the first paid pilot send" removed; replaced by the design's sequencing rule (no pilot send until publication) | reg §7 |
| N3 | One rule: a ⟨LOCK⟩ outside the lock block names the lock-block value of the same field, is never filled in place and counts as a literal | §23a, §25 Guards |
| N4 | "The freeze" = the H1 lock commit (§23a, §26). "Freeze record" for the salt commitment replaced by the H2 record (sealing follows H2; reg already put the salt at H2); §5 "no silent tool substitution after the freeze" notes the H2 census subset is logged, not a substitution; §8 9c fallback reads "before H2" (where §21 item 4 freezes the 9c thresholds) | §3, §5, §8, §23, §23a, §26, §25 Writer isolation; reg §3 |
| N5 | Registration H2 template adds effort and thinking confirmation, status feed, ST's Annex F/G file and salt | reg §6 step 7, §12 |
| N6 | Registration §14 split: options in design Appendix Z vs options only in owner packet b132 (K 2/5, r 3, refusal variants, clustering yes, onset no, zero-cost re-run, treatment change) | reg §14 |
| N7 | Neutral title "design v6.7 ..."; status sentence says H1 status comes only from the §23a log line; no "draft" or "not sealed" in header lines 1-13 | header, App. Z |
| r1 | §12 "(v6.4: U <= 2,500,000 ...)", "(v6.4: 19,310,352)" and §13 "v6.3's ... 4.00" moved to Appendix Z | §12, §13, App. Z |
| r2 | §23a points to the banned-word list in "the §25 preamble" | §23a |
| r3 | Pacing re-evaluation: limits from the last dev-round headers (dev rounds run at C_dev) compared with one worker's rate at the chosen C | §11, §25 Arm fairness |

Wording deviation (reported to the coordinator): the brief asked for the label "research-added, pending owner sight".
"pending" is a §25 banned word counted over the scanned part (count must be 0), so the hashed text says "research-added,
owner sight outstanding" (also for OS-8 and OS-9, relayed as "pending owner sight"); meaning unchanged. RN-3: every owner
cell is a whole b136 line, so each keeps its full "; recorded/confirmed/stated/restated 2026-12-10 HH:MM EST" tail.

Byte note: the working-tree `b136-h1-literals.md` is CRLF (autocrlf); the literals were copied from its LF content and
the OL self-check compares against the git blob of b136 at HEAD (1564517e4 included). The v6.7 file has 0 CR bytes.
