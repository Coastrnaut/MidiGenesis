# b146: coverage and quality review of the research allocation draft (alloc-research.md)

Non-writer review, doc-only, 2026-12-10 ~18:20 EST. Input: `C:/GIT/MidiGenesis-tmp/alloc-research.md` (148 lines, 51 RP
rows, 30 B rows) against steer.md at 844e3741f (§1-§10), 93335f23b (CR-01..32), 3294afcef (§11.6, §11.8.4, §11.10),
`docs/lab/paper/ledger.json` (181 features) and a `git grep` of docs/lab for RP-188..239. Outcome-blind: no run
output and no rulings-2026-12-10.md read; no holdout path touched. Owner 18:05/18:11/18:14/18:15 words were checked
only as the draft quotes them (it paraphrases them; see F-13).

## 1. Coverage: steer.md and CR-01..32 research items to rows

Mapped once, correctly (24): §2 key-5 facts → 205; quiet window/CR-23 → 206; §3 P-line scale reference → 207;
§4 six living docs → 195, research CLAUDE.md section → 236; §5.1 floor/CR-16 record → 191; §5.2 docs goal → 189/223/194;
§5.5 RC1 draft → 188; §7 coverage index/CR-11 → 209; §8 B1/CR-15 → 201; G2/G3 + §9 N=4 recompute → 190; 50 lines/CR-17
→ 196; Q9/Q10/Q11 → 197/198/199; 12 F0/CR-18 → 200; method 8/10 → 208; RC1 closeout, E44-r2/CR-28 → 192; after-T6
items 1-12 → 210-221; B2 ST/RT/CR-14 → 202; P5 + probe/CR-24 → 204; P2/CR-25 → 205; RP-031 stage 2 → 031;
supplement → 193; 11.10 Q1/Q3/Q4/Q5-6/Q9 + DM-046/047 → 228/230/229/232/231. CR-29 (no research task) correctly has no row.

**Missing (2):**
- **M1. MG-1010 AC06**, the RC1 cost baseline, which steer §5 item 6 (CR-04) makes "a post-X06 research receipt". No row.
- **M2. Research share of the residual allocation**: steer §10 "Scope ... residual allocation (decision 8) | lead,
  research, owner window". No row and no acceptance text covers research's disposition of the §7 residuals.

**Duplicated or double-mapped (4):**
- **D1. R19-07** is folded into RP-190 (Folds column) and is also RP-197's case base ("cases r19-07 (b76)").
- **D2. R19-36** (REV01-18 closeout) goes to RP-192 through RP-A, but b70 part 5 row 36 and b76/r19-36 map it to RP-189.
- **D3. DV-12 doc-count check** sits in both B16 and B24.
- **D4. RP-189 and RP-233** are two inventories of the same docs/lab files. They are not duplicates, but one file walk can serve both.

**Fold errors (3):**
- **E1.** §0 says RP-188..195 keep "the same subjects". RP-189 (audit: reviews.md/experiments.md consolidation) and
  RP-195 (audit: findings-backlog upkeep and relay) now hold different subjects.
- **E2.** "B→195" is wrong. RP-B is *Lessons (R19-03, 18)* (b73 §4), not upkeep. The audit RP-195 work ("place the 6
  entries that block the 400 USD study before its pilot", b73 §4) now has no row.
- **E3.** RP-190's Folds column copies RP-D (R19-07, 16, 21, 28, 32), but b103 l.56 defers R19-21, and b70/b84 B2 move
  R19-15, 19 and 29 into RP-190. R19-29, the independent design red team, is the RP-196 work, yet draft §D3 drops it as "not in steer".

## 2. Acceptance quality (vague rows: 15)

Each item gives the replacement text:
- RP-188: "a non-writer re-check, committed with file:line citations, finds 0 unsupported and 0 contradicted claims".
- RP-190: "each steer §8 value (≥2 of 8; 2..14 of 16; 16U ≤ 40,000,000; 20%; 10 points; 0.10/0.90) appears in v6.5 with the same value and condition; ST ticks a value-by-value table" (replaces "verbatim in meaning").
- RP-192: "non-writer reviewer PASS". RP-204: "protocol states P5 fields are cost/process only; 0 P5 values cited in RC1 or study text (grep receipt)". RP-207: add "P1 field list committed (sha) before first use (steer §3)".
- After-T6 rows have no fixed list. Prefix each with "committed (sha) before the run": RP-211 residue metric list; RP-212 agreement statistic; RP-213 relation list; RP-214 seed set and spread statistic; RP-215 scope file of songs; RP-216 protocol, plus "every pre-registered measure reported, 0 RC1 records used"; RP-217 name the N1/N3/N5 source (doc + line); RP-218 comparison list; RP-219 format list, one log per format; RP-220 measures on B12 fixtures; RP-221 check list, each with a planted pass and a planted fail.

## 3. Predecessors (cycles: 2; missing engineering B links: 7)

- **C1 (cycle). RP-190 ↔ RP-196.** RP-190 lists RP-196 "(for lock)", and RP-196 lists RP-190. Fix: drop RP-196 from
  RP-190; the lock already sits in RP-203, which has both. RP-196 keeps "RP-190 (v6.5 text committed)".
- **C2 (cycle). RP-234 ↔ B26.** RP-234 needs B26, and B26 needs RP-234. Fix: B26 predecessor "RP-233", with B26 landing in the same gated change as RP-234 (co-requisite, not predecessor).
- **Missing links:**
  - RP-194: add "eng: B16; MG-1099" (b103 l.56: "R19-37 merged to MG-1099"; b70 row 37).
  - RP-235: add "eng: B27" (its acceptance uses the B27 check).
  - RP-200: write "B2 (1, 2), B4/NE6' (7), B3/NE5' (10)" for the named contracts.
  - RP-202: "NE6'" → "B4 (NE6')".
  - RP-197: "B2 (G1 census)".
  - B1: "GEN adapter" → "B2".
- **Ordering advice (not a cycle).** Make RP-223 follow RP-234, so readers are re-pointed once (renames before merges).

## 4. Existing RP ids and id clashes

- ledger.json holds RP-001..157 and RP-164..187. Only RP-031 (in_progress) covers a row. Related done work, worth
  citing so it is not redone: RP-033 Replication (→ 222), RP-173 traceability (→ 229), RP-175 power recheck (→ 190),
  RP-181 stale script lines (→ 225/227), RP-182 scripts/r6 → experiments switch (→ 234/235), RP-186 docs to lab (→ 223).
  No open RP duplicates any row.
- RP-188..237 do not clash with ledger.json. In docs/lab (97 grep hits, 21 files) they appear only as the audit/b73
  proposal labels and these cross-references:
  - **K1:** RP-189 and RP-195 subjects differ from the audit (E1). They are cited with the old subject in b70 part 5, b76/r19-36 and b73.
  - **K2:** b76/README l.43 says "Existing RP-194" (already flagged by b102).
  - **K3:** b16 l.309-315 uses "RP-196" as an *example* id for R19-07. It is illustrative, not an assignment, so there is no clash.
- RP-238 is free (no hit), for M1.

## 5. Scope and money

- **S1.** Steer §4 says research's terminology commits make "no folder renames". RP-234 and RP-237 rename and move
  folders, so they rest only on the owner's 18:14/18:15 words, which the draft paraphrases ("All live files; frozen
  kept"). Fix: quote them verbatim with EST time and session in both rows and in §D, and state that for these rows they supersede steer §4's sentence.
- **S2. RP-218 (REAPER)** can imply money: "REAPER install and any licence purchase" is owner-later (steer §10). Add to
  predecessors: "owner REAPER install and licence decision; no purchase under this feature".
- **S3.** RP-223..227, 233..237 and the parked RP-228..232 are outside steer 844e3741f. They rest on the owner's
  18:11/18:14/18:15 words. Keep them, with those quotes (S1). Parked rows add no work now, which matches 11.10 Q10.
- **S4. RP-225** improves docs/lab Python that the Round 8 all-C++ direction (owner 12-07, incl. research docs/lab
  tools) may port. Scope it to "tools not scheduled for a C++ port in the Round 8 plan", or ask the owner (§D).
- **S5.** B18 omits DV-01 (metamodel, 11.8.4 Wave 0). Add "DV-01" to B18's title.
- No row adds money: P5 5 and P2 60 sit inside the approved lane caps, RP-212 is local at 0 USD, and RP-203 is a draft
  only. No MG id is assigned.

## 6. Exact proposed row edits

1. §0 bullet 2: replace "for the same subjects" with "for the same subjects, except RP-189 (was reviews/experiments
   consolidation, now the docs/lab inventory) and RP-195 (was findings-backlog upkeep, now living-doc terminology)".
2. RP-190 Folds: "folds RP-D (R19-07 rubric text, 16, 28, 32; R19-21 deferred per b103) and R19-15, 19 (b84 B2)".
   Predecessors: "RP-191". Acceptance: as in §2.
3. RP-196 Folds: add "R19-29 (b84 M9: independent design red team)". Predecessors: "RP-190 (v6.5 text committed)". In §D3, delete "R19-29".
4. RP-197 Scope: "cases from b76 r19-07 used as planted cases; the R19-07 fold stays in RP-190". Predecessors: "eng: B2 (G1 census)".
5. RP-192 Folds: "RP-A (R19-01, 02, 09, 17, 36)". Add a note: "b70 row 36 / b76 r19-36 'extend RP-189' superseded". Acceptance: "non-writer reviewer PASS".
6. RP-190 or RP-203 acceptance: add "the 6 findings-backlog entries that block the study pilot (audit RP-195 / b73 §4) are placed, each with a commit".
7. §C Folds: "B→195" → "B (lessons R19-03, 18): not in steer, no row (§D3)". Add RP-B to §D3.
8. RP-194 Predecessors: "RP-189; RP-223; X06; eng: B16, MG-1099; owner per-path approval".
9. RP-200 Predecessors: write the contracts as "B2 (1, 2) ... B4/NE6' (7) ... B3/NE5' + MG-1134 (10)".
10. RP-202 Predecessors: "eng: MG-1079 FR-002, MG-1127, B4 (NE6')".
11. RP-209 Acceptance: add "research disposition (agree / amend, with reason) for each §7 residual (8 need-a-feature, 6
    AC-closed, 5 deferred) recorded beside the lead's rows before the allocation window" (closes M2).
12. New row **RP-238 | MG-1010 AC06 RC1 cost-baseline receipt (post-X06) | billed vs booked per RC1 entry from released
    files, frozen build only, never pooled | receipt with file sha256 per figure; 0 P-line or optimised-build values; non-writer PASS | X06; RP-192 | P3 | new (steer §5.6, CR-04) |** RP (research Spec Kit feature). Update §C: 52 rows, 51 new ids RP-188..238, P3 19.
13. RP-218 Predecessors: add "owner REAPER install/licence decision (steer §10); no purchase". Acceptance as in §2.
14. RP-225 Scope: add "excluding tools the Round 8 plan ports to C++".
15. RP-234 and RP-237 Scope: quote the owner's 18:14/18:15 words verbatim, with EST time, and note they supersede steer §4 "no folder renames" for these rows.
16. RP-235 Predecessors: "RP-233; RP-195; eng: B27".
17. RP-223 Predecessors: add "RP-234 (renames first)".
18. B1 Predecessor: "B2 (GEN adapter); MG-1127". B26 Predecessor: "RP-233; lands with RP-234 in one gated change".
19. B16: "interim count check; folds into B24 (DV-12) at Wave 0". B18 title: add "DV-01 metamodel".
20. Acceptance rewrites for RP-188, 204, 207, 211-217, 219-221 exactly as in §2.

## 7. Counts

Steer/CR research items checked 26: mapped 24, missing 2 (M1, M2). Double-mapped 4 (D1-D4). Fold errors 3 (E1-E3).
Vague acceptances 15 of 51. Cycles 2 (C1, C2). Missing B or eng links 7. Id clashes with ledger.json 0; doc-label
subject drifts 2 (RP-189, RP-195); illustrative-only use 1 (RP-196 in b16). Scope flags 5 (S1-S5); money added 0.
Proposed edits 20.
