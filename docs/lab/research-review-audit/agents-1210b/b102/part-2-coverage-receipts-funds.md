# B102 part 2 (13.R10): coverage index (R9 Q1), receipts and E44 (R9 Q5), remaining funds

Doc-only research agent, Thu 2026-12-10 ~14:05 EST, research/paper at e0cd9ed0b. Nothing was built, run, sent,
spent, committed or edited outside this new file. Outcome-blind: no RC1 or exploratory result file, cells.jsonl or
MidiGenesis-out content was read. Of the rulings file only §79 and §83-§86 were read, by line range. No holdout path
was opened, listed or searched. Labels: **V** verified in the named file or commit; **R** reported by the lead or a
ruling, not re-executed; **I** this file's interpretation or proposal; **U** unknown.

Inputs: R9 = `C:/GIT/MidiGenesis-tmp/r6/r9.md` §2.1-§2.6 and §8; b76 (README, r19-32 register, r19-36); b85r6
part-1-2; b96; b97; b99; b100; b80; surplus-options/ (README, p1-p4, lead-figures); `docs/lab/paper/ledger.json`.

Vocabulary used for research-owned rows (I): **keep** (stays live in its home, with its blocker named),
**merge** (folded into a named canonical home; its acceptance travels with it), **defer to Round 9** (no work and no
authority now), **close with evidence** (done, superseded or moot, with the evidence named), **drop with reason**.
R9's codes map as: RP, N, A, B -> keep; RT, F, AC -> merge; D -> defer to Round 9; S -> close with evidence (I).

## 2. Coverage index

### 2.1 Totals against R9
| Source set | R9 total | Owner | Disposition here | Reconciles |
|---|---:|---|---|---|
| §12.5.3 rows | 64 (split 1/31/33, alias 22+25, 60+62) | engineering | engineering file pending (~15:15) | n/a |
| G commitments | 10 | engineering | engineering file pending (~15:15) | n/a |
| Topics T01-T26 | 26 | engineering | engineering file pending (~15:15) | n/a |
| F0 packages | 7 (F0a-1..2, F0b-1..5) | engineering (F0a-2 research) | engineering file pending (~15:15); F0a-2 below | n/a |
| R19 tasks | 40 | research | keep 20, merge 17, defer 2, close 1, drop 0 | 40 = 40 (I) |
| Readiness register | 102 | research file, four sides | keep 77, merge 23, defer 1, close 1, drop 0 | 102 = 102 (I) |
| RP ledger records | 181 (180 done, RP-031 in_progress) | research | close with evidence 180, keep 1 | 181 = 181 (V counts) |

V: ledger.json has 181 records, 180 `done`, RP-031 `in_progress`; R9 §1 states the same. V: the register's own
counts (§3.3) are 102 rows (owner 21, lead 13, engineering 39, research 29; open 58, drafted 18, blocked 25, moot 1,
pass 0), and R9 §2.5 gives the same ranges (O01-21, L01-13, E01-39, R01-29).

### 2.2 R19 tasks (40), one disposition each
R9's codes in brackets. Count check: R9 has B 12, RT 13, RP 10, F 3, S 1, D 1 = 40 (V, counted in R9 §2.3).

| Disposition | n | R19 ids, home and blocker |
|---|---:|---|
| keep (active $0 work) | 10 | 06 [RP] tool inventory, b76 partial; 07 [RP] Q1-Q11 cases, b76 partial, b101 M2/M3; 10 [RP] claim matrix patch, home R19-02/09 until an id exists; 15 [RP] matched arms, b98 part 1 + b101 M1/M7/M8/M12; 17 [RP] limitations, b76 partial, slots after T6; 19 [RP] method-10 grid, rerun at funded n; 28 [RP] prereg coverage, refreshed against v4 only (6be9b1fd7); 29 [RP] b101 exists (09cc69fc5), 32 findings to disposition by someone other than the writer; 32 [RP] register, refresh against v5 + b101; 36 [RP] REV table, final after T6 + REV-17 |
| keep (blocked, blocker named) | 10 | 01 [B] receipt 1 stage 2, T6 release; 02 [B] A-J slots, T6 release; 09 [B] A-D final, T6; 11 [B] reproduction legs, lead builds/receipts; 16 [B] writer custodian/pool/seal, owner; 24 [B] O4 session, owner + MG-1140; 25 [B] manuscript final, T6; 26 [B] technical report final, needs 01/09/11; 27 [B] songwriter guide, O lane and O4; 33 [B] REV-17 final fact review, filled text |
| merge | 17 | 03 [RT] -> 18; 04 [RT] -> 02 + b95 plans; 08 [RT] -> 24; 12 [RT] -> b3/b17 packet; 13 [RT] -> 12; 14 [RT] -> MG-1099/1112-1126 census (engineering); 18 [F] -> receipt 4; 20 [RT] -> 07; 22 [RT] -> 12; 23 [RT] -> separate-ledger decision (R9 §8 item 3); 31 [RT] -> 14; 34 [RT] -> 29; 35 [RT] -> 32; 37 [B] -> MG-1099 / B5 docs (see flag 2); 38 [RT] -> 18; 39 [F] -> R10 owner packet + receipt 4; 40 [F] -> receipt 4 |
| defer to Round 9 | 2 | 21 [B] new funding amendment and cap (no cap; b101 B1/B2 open); 30 [D] venue/artifact plan (owner publication decision) |
| close with evidence | 1 | 05 [S] superseded by the v5 prospective design; the legacy H2/H3 crosswalk and sealed rules stay untouched |

R19-37 is coded B in R9 and placed under merge here (I): its only live part is the MG-1099 mapping, which is
engineering work; research keeps no task of its own until an id is allocated.

### 2.3 Readiness register (102), one disposition each (by range)
R9 §2.5 range codes, mapped. Every row keeps its register stop condition; no row is pass (V, register §3.3).

| Rows | n | R9 | Here | Note (research-relevant only) |
|---|---:|---|---|---|
| O-01..O-05 | 5 | B | keep | owner design questions; writer isolation settled (673d6cf73, V), pool rules open |
| O-06 | 1 | D | defer to Round 9 | optional owner-only appendix; existing O4/O8 not re-asked |
| O-07..O-21 | 15 | B | keep | O-09/O-10 cap and keys after F0 + review; O-21 floor before pricing |
| L-01, L-03, L-04, L-06, L-08..L-11, L-13 | 9 | B | keep | L-01 needs T6/X06 receipts, not the old blanket clause |
| L-02, L-05 | 2 | A | keep | L-02 main consolidation per owner gating amendment (R) |
| L-07 | 1 | RP | keep | RP-190 is a proposal label, absent from the ledger (V) |
| L-12 | 1 | AC | merge | -> MG-1134 kept MIDI/project/index |
| E-01..E-04, E-07, E-12..E-15 | 9 | A | keep | engineering confirms |
| E-08..E-10, E-18..E-21 | 7 | N | keep | new contracts, no id (FS-D, NE5', NE6', GEN census) |
| E-16 | 1 | B | keep | MG-1135 reserved; blocked on owner O-17 |
| E-05, E-06, E-11, E-17, E-22..E-39 | 22 | AC (E-11 B, folded) | merge | E-35/E-36/E-39 had "no id" in the register; R9 folds them into 1127/1079/1134 (I: closes the id gap if engineering accepts) |
| R-01, R-03..R-29 | 28 | RP | keep | $0 research; R-04, R-05, R-21, R-29 open now (register §6) |
| R-02 | 1 | RP | close with evidence | register: moot, "guards leave the endpoint" (b75:445-446) "if v3 holds"; re-check against v5 before closing (flag 3) |

Sums: keep 20 + 12 + 17 + 28 = 77; merge 1 + 22 = 23; defer 1; close 1 (I).

### 2.4 RP ledger rows (181) and proposal labels
- RP-001..030, 032..157, 164..187 (180, `done`): **close with evidence** = the recorded ledger status; no reopen; newer
  R19 scope is not passed by association (R9 §2.6, agreed).
- RP-031 (`in_progress`): **keep**; it closes with T6 release and the receipts, not with stage 2's end alone (I).
- Gaps 158-163 are not records (R9, agreed). RP-188..195 are proposal labels in agents-1210b files, not records
  (V: absent from ledger.json); none is counted in 181. Known homes: RP-190 -> R19-32 / L-07; RP-194 -> R19-37. The
  other six labels' R19 homes are in b70 part 5, not re-read here (U).

### 2.5 Engineering-owned sets: engineering file pending (~15:15); research-relevant flags only
- **§12.5.3:** 16 rows are coded RP (10, 12, 14, 18, 21, 22+25, 23, 27, 28, 31b, 35, 48, 58, 60+62, 61, 63; I count).
  None has an RP id; they are research proposals for after X06. Rows 12 and 14 (MIDI-lane defect synthesis, failure
  replay) read run outcomes, so they wait for T6 release and are stratified by build, never pooled with RC1 (R9).
  Row 37 (S): the sealed H2/H3 rules stay until an owner amendment.
- **Gs:** G1 (RC1 closeout and four receipts) and G8 (prospective design) are research work; G9 (O4/O8 appendix) is
  owner-only descriptive. G1 must not depend on the new paid study (R9, agreed; b85r6 §1.3).
- **Topics:** T04 (NE5') depends on R19-07's case set; T11 (NE6') carries a "separate research rule"; T21 keeps the
  frozen E31/E32 rows unreplaced; T25 is the reproduction-label contract research needs for R19-11.
- **F0:** F0a-2 (design) is research's (R19-15/16/28, writer rule, hard tables). F0b-4 pricing: see §5.3. The F0
  matrix at R8 is 12 sub-checks (0 PASS, 9 FAIL, 3 BLOCKED-UNKNOWN; R), not 7 packages.

### 2.6 Lost or duplicated scope (research side)
1. **R19-10 may be lost (I).** R9 homes it in R19-02/09 with no id; b76 README says it needs a new RP id first. Keep
   it inside R19-02/09 until the owner allocates; record the claim-matrix patch as an R19-02 acceptance line.
2. **R19-37 wording (V).** b76 README calls it "Existing RP-194"; ledger.json has no RP-194. The README line should
   read "proposed RP-194" at its next edit.
3. **R-02 conflict (V).** Register says moot under v3; R9 codes R-01..R-03 RP. Check the guard rule in v5 (b98) before
   closing; if v5 reintroduces guards at the endpoint, R-02 reopens as keep.
4. **Stale counts (V).** b76 README says the register has "86 prerequisite rows"; the file has 102 since 6be9b1fd7.
   The register and R19-28 trace are refreshed against v4, not v5 or b101's 32 findings (R9 §2.5 agrees).
5. **Name drift (V).** The register uses NE5''/NE6''/NE7''; R9 uses NE5'/NE6'/NE7'. Same items (I); one spelling at
   the next refresh. R9's E-range paraphrases differ from register row text (e.g. E-30/E-31); the register row text
   and stop conditions govern.
6. **Alias pairs (I, no lost acceptance if the home lists the alias):** 29/34, 32/35, 07/20, 12/13/22, 14/31,
   18/38, 39/40, 03->18, 08->24.
7. **New overlap scope (I).** L-10's overlap audit list predates P1/P2/P5. Add the P1, P2 and P5 brief pools (and
   any P3 seeds) so the 400 USD pool is shown disjoint from them.
8. **Label collision (V).** "R-1..R-4" is used for closeout receipts (this brief), supplement blocks R-1..R-6 and
   register rows R-01..R-29. Use "Receipt 1..4" in closeout text (I).

No new id is proposed here; any allocation needs the owner's words (R9 §2.3, agreed).

## 4. Receipts, E44, R19 status, REV-17 and the residual minors

### 4.1 Receipts 1-4
| Receipt | Current state | What closes it |
|---|---|---|
| **1 Record (inventory)**, b96 623483ccc (V) | Stage 1 done: 82 process rows, disk snapshot 12:57-12:59 EST, out HEAD f7d57f79a (V). By then 23 ended-recorded, 39 queued, 3 running, 8 ended with status unread, 9 not-run, declared, stopped or closed early (V, b96 §9). Seven unknowns listed (b96 §10). **Stale since (I):** the E44-r2 row reads "approved, not yet run"; it ran (§79). The P5, P1, P2, P3 and key-4 stream lines (§82-§86) have no rows. | Stage 2 after T6 release: refresh every row, add the §79 E44-r2 row and the P-lines as post-RC1 rows (Slot K), close the b96 §10 unknowns, then X06 XC-09 inventory (b85r6 §1.2) |
| **2 Review**, b97 076ed1d28 (V) | 42 findings: 2 blockers, 11 majors, 29 minors; 20 placeholders, 6 time-bound sentences (V). Blockers and majors 13/13 fixed in 0a9acc7a7 (b99, V). Minors: 25 fixed + M-05 already met in 61fe0b6ab (b100, V); M-26 sourced in 7ec6d6ec3 (V). **Open: M-28, M-29**; the 20 placeholders wait for T6 (V). | Independent reviewer on a named SHA, every finding dispositioned, 0 open blocker or major, REV-17 rerun on filled text (b85r6 §1.2 receipt 2) |
| **3 Provenance, reproduction, limitations** (b85r6) | Paid half of XC-10 done 1,541/1,541 (R, b85r6); bin-root 46/46, secret sweep, W/WSL/macOS legs, §70 truncation bounds and the ~6.40 USD residue still open (R); reproduction legs queued at the b96 snapshot (V). §79 adds one Slot D sentence (V). | Each leg "reproduced within T" or "not reproduced: reason"; folders checked against manifests after the window; residue reconciled or stated with its effect |
| **4 First draft + transition** (b85r6) | Not started; depends on 1-3 (V, b85r6) | Named research/paper SHA (no tag), A-D counts with denominators, 26-topic crosswalk with the lead's columns, owner packet |

### 4.2 E44-r2 (rulings §79)
- **Fact (R, lead 13:20 EST):** ran 13:05:20-13:20:20 with no build or test load, same command, hash-checked copy (491
  files), fixtures from 3b30d4a9b, mg_evidence 07c1b190; hit the 900 s bound, rc=124; envelope.json and stderr empty
  (e3b0c442…); no new E-44 files; hashes in outputs.sha256.
- **Reported as is (V, §79):** "analysis-only rerun at the same 900 s bound timed out (rc=124) with no build load; no
  output". Separate post-RC1 row, never in place of the frozen row.
- **Frozen E44 row:** not_run of record, class D final (V, §79). Load is ruled out as the cause.
- **E44-r2 row class:** D final (I, by b85r6 §2.1: "a second timeout or an error: D final"). §79 itself does not name
  the r2 row's class; confirm at stage 2.
- **No longer bound, no second rerun** (V, §79). Round 8 profiling of `mg_evidence entry analyze` is diagnostic only and
  never feeds the RC1 record (V, §79); R9 §2.2 files it as an offline health proposal (engineering).
- b80 E2 and b85r6 §2.1 placed E44-r2 "at the E13 wall-go boundary"; it ran instead in a no-load slot. That fits the
  intent; record the actual conditions in the row (I).

### 4.3 R19 status (research view)
- b76 partials: 6 (06, 07, 17, 28, 32, 36), none complete; 28 and 32 refreshed against v4 (6be9b1fd7), not v5/b101 (V).
- R19-29: b101 (09cc69fc5) is the independent red team of v5: 2 blockers, 13 majors, 17 minors, all open (V, R9 §1).
- Blocked on T6 or evidence: 01, 02, 09, 25, 26, 27, 33; on the owner: 16, 21, 24, 30; on engineering: 11 (V, b76
  README; I for 27's O-lane dependency now that O is ending).
- Merged or closed: 18 rows per §2.2. No R19 task is passed by this file.

### 4.4 REV-17 and the open minors
- **REV-17:** "blocked with limitation" (V, r19-36:58). First pass and fixes are recorded (a620862bd .. e1a3f60dc;
  DOI a769c746b; count 113 4b1009bb1). **Closes when:** the citation, locator and number check is rerun on the filled
  manuscript and technical report after T6 release (XC-25, b80 E12), which waits on E11 / XC-24 (V, b80). Then R19-33
  and the REV table refresh (R19-36).
- **M-28** ("every review of it was a simulated, AI-assisted pass"): **closes when** the receipt 2 reviewer is named
  and the review form is known; the sentence then states the actual form (internal AI-assisted, or independent with
  who). It cannot be edited before that review exists (V, b100).
- **M-29** (matrix row C01-R2, `supports` but `counted = False`): **closes when** someone reads the matrix generator to
  confirm why the row is uncounted (empty bibkey is the unverified guess, V, b100) and the note is produced by the
  generator into `validation-report.md`, not by hand. No manuscript total changes (V, b97 B5).

## 5. Remaining funds: P1, P2, P3 and the key-4 runner (rulings §83-§86)

### 5.1 Lines, keys and boundaries (V unless marked)
| Line | Key / build | Cap, size | Boundary | Adds to paper | Adds to product |
|---|---|---|---|---|---|
| P1 MIDI production | key 4, own stream and ledger, cap file ≤200; v2 65bcd68d7 with O's optimised flags, "optimised build" on every song (§85, §86) | 120 USD, ~175 songs; first of cap or size ends it | **Exploratory, not evidence**: "not evidence and makes no claims" (p1). Reports song count, USD/song, wall time, stops; no quality scores | at most one Slot K process line (I) | high: songs for the owner's Ableton use, the original goal |
| P2 O extension | key 5 after O and P5 (§86) | 60 USD, ~50 pairs, own ledger line apart from O's 305 | Exploratory build comparison, "O-ext, added after O started"; never pooled into O's primary; pooled only as a labelled sensitivity row (p2) | Slot K beside O (I) | whether the optimised build is better per USD |
| P3 RR-6+ | key 3, frozen 3190b5597 (§86) | 60 USD on top of the supplement's 150, seeds 33-36 | Exploratory replicate, "RR-6+, added after RR started"; never pooled into RR's registered criterion (p3) | narrower replication intervals, Slot K only (b99 D-02: RR only in Slot K) | low |
| P4 T1b-ext | - | - | **Not approved** (§85); not run; its money is not reassigned | none | none |

- None of the P lines is part of "experiments done" (CLAUDE.md: RP-031 stage 2, R-1..R-6, 40 offline entries), so none
  should hold T6; the T6 message states their state as it is, as b80 does for M6b/RR (I; needs a ruling line).
- Each line runs under its own deviation item quoting the owner's words, GO per line after research reads the lead's
  protocol sha (§85). P1 may start on hashed, ordered, committed batches of ≥25 isolated-writer briefs (§86 addendum).
- Key-4 runner GO conditions 1-6 (§86): fence key 4 off the frozen ledger by one logged command; one writer per ledger
  with a planted two-stream test; key 3 never rolls onto key 4; quiet window pauses P1/P2; briefs first; P1 protocol
  records build, flags, stream name and deviation item. Research reviews fence report, planted test and protocol.

### 5.2 Conflict to flag (I)
CLAUDE.md's paid key switching rule rolls a refused key to the next one (2->3->4->5). §86 forbids key 3 -> key 4 for
the frozen ring (a spend refusal stops the line; the rest waits for key 5 after the optimised stream ends). The lead's
driver config must encode the §86 map, not the generic chain, and the planted test should include a key-3 refusal.
P1 on key 4 has no next key under the map: a key-4 refusal should end P1 with the unfunded part "not run (funds)"
(I, by analogy with §85 (a); unlikely at cap 120 against ~200).

### 5.3 May the P lines inform F0b-4 pricing without contaminating the 400 USD study?
Yes, narrowly (I), on these terms:
1. **Fields:** cost and process only: billed and booked USD per request and per song, token counts, wall time,
   refusals, retries, stops. No adherence, form, metric, quality or listening field is read for F0.
2. **Labels:** every figure carries its build ("optimised build v2 65bcd68d7" for P1/P2; "frozen 3190b5597" for P3)
   and route (aisong or bench, not the GEN adapter). R9 F0b-4 calls even P5 "scale only"; the same holds here: a scale
   and sanity reference beside F0's priced bounds, never a substitute for L-06's all-attempt same-ceiling pilot.
3. **Never design-tuning:** no choice of N, C, ceilings, tool set, arms, briefs, floor or n is taken from these lines
   (surplus README: "Nothing from these lines tunes the 400 USD study's design", V). Choices fixed before price stay
   fixed (R9 §8 item 1).
4. **Access record:** the field list read for F0 is fixed before the read and logged in the outcome-access log
   (register R-13, R-28).
5. **Pools:** P1/P2 briefs are disjoint from the 400 USD pool (surplus README, V); L-10's overlap audit adds them
   (flag 2.6.7).

### 5.4 Leftover money
- Unspent money stays unspent unless the owner gives new words: §83 ("Unspent money is not a reason to run"), and §86
  for key 4's ~80 beyond P1's 120 (V).
- Forecasts (R): §83 ~320-350 unspent before the P lines; surplus README ~230-280; P1+P2+P3 caps total 240.
- A line ends at the first of cap or size (§85 addendum); no line starts after Sat 22:30 EST (lead-figures, R); keys
  expire Dec 13 (CLAUDE.md, V). New replicates, larger n or reopened lines need the owner's words and a protocol
  fixed before the first send (§83). Unfunded parts are reported "not run (funds)" (§85).

## Summary

- Research rows reconcile: R19 40 (keep 20, merge 17, defer 2, close 1), register 102 (keep 77, merge 23, defer 1,
  close 1), RP 181 (180 closed as recorded, RP-031 kept); engineering sets pending the ~15:15 file.
- Scope flags: R19-10 at risk of loss, R19-37 "existing RP-194" wording, R-02 moot vs RP, stale 86-row count, NE prime
  drift, P1/P2/P5 pools missing from L-10, "R-1..R-4" label collision.
- Receipts: 1 stage 1 done but stale (E44-r2, P lines); 2 has M-28/M-29 open plus 20 T6 placeholders; 3 and 4 open.
- E44-r2: rc=124 at 900 s, reported as is, separate row (D final by b85r6 rule, confirm); frozen row not_run D.
- P1/P2/P3 are exploratory, never pooled; cost/process fields may scale F0b-4 only, labelled by build; ~80 on key 4
  and any other leftover stays unspent without new owner words; §86 key map overrides the generic key-switch chain.
