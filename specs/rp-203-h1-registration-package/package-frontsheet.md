# RP-203 H1 registration package: front sheet (draft only)

Research, doc-only, 2026-12-10 (EST, written ~19:40-20:15). Outcome-blind: no RC1 or lane result, cells file,
MidiGenesis-out folder or rulings-2026-12-10.md read; no holdout path opened or searched. **0 registration and 0 USD
under RP-203**: nothing here hashes H1, seals, registers, publishes, opens a key or spends.

**Package** = this front sheet + the registration text. The registration text is
`docs/lab/research-review-audit/agents-1210b/b151-h1-registration-v3.md` (v3, 0f22c0c34) until the non-writer review of
v3 and design v6.6 ends and RP-190 locks H1; then the next registration version, with `registration-notes.md` applied,
replaces it (task T009). v3 is not edited by this feature.

**Sources**: v3 and design v6.6 at 0f22c0c34; gap list `agents-1210b/b141-h1-registration-draft.md` §14 (57c7d1783);
owner literals `agents-1210b/b136-h1-literals.md` (6ea69dd64); RP-190 record
`specs/rp-190-400-usd-study-design/lock-readiness.md` and `design-notes.md` (this session, uncommitted); research ledger
`docs/lab/paper/ledger.json` (at HEAD 0f22c0c34); engineering pending ledger on
`origin/round8/integ` at a6314cbee; steer `docs/lab/engineering/steer.md` at 844e3741f §8-§9.

**Verdict key**: MET, NOT MET, BLOCKED as in RP-190 FR-009. A predecessor is PASS only with a committed record (ledger
"done" with evidence, or an engineering "pass" record), given by a non-writer where the row needs one.

## Verdict summary

| # | Ledger acceptance item | Verdict |
|---|---|---|
| P1 | Package cites the H1 sha256 | **BLOCKED** (H1 not hashed; RP-190 not locked) |
| P2 | Every b141 §14 gap closed | **NOT MET** (5/5 numbered closed; 5 of 6 "not placed" closed or closed by reference; glossary open, RN-4) |
| P3 | Predecessors B1, B2, F0 exit, MG-1096 and design review shown PASS | **BLOCKED** (0 of 13 rows PASS; table below) |
| P4 | Owner literals L2, L3, L6 filled verbatim from b136 (18:19) | **NOT MET** (bodies verbatim, but each drops the "; recorded 2026-12-10 18:19 EST" tail; RN-3) |
| P5 | Only the owner authority line left blank until given | **MET** in this front sheet (1 blank line, 0 other owner blanks); v3 has no authority line yet (RN-5) |
| P6 | 0 registration and 0 USD under this feature | **MET** |

## 1. H1 citation (P1)

```
H1 = sha256(git cat-file blob <commit>:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.6.md, bytes [0, start of line "## Appendix Z (not hashed)")) = <AT LOCK>
```

The line is the exact §23a log-line form (design v6.6 l.686; v3 §6 step 2 and §12). It is filled only from the H1 log
written at the lock. For orientation only: RP-190 ran the byte rule as a dry run on the draft blob (lock-readiness.md
§6); that dry hex is **not** H1 and is not cited here.

## 2. Predecessors (P3)

State at writing. "Record that will hold the PASS" is where the PM will read it.

| Predecessor | State | Source of the state | Record that will hold the PASS | Actor |
|---|---|---|---|---|
| B1 study method (steer §8 items 1-5) | NOT PASS (open) | steer 844e3741f §8 "B1, study method: open"; RP-201 pending | RP-201 record with 5 receipt hashes; MG-1152 both-arm F0b-4 receipt | lead (MG-1152), ST, RT, research (RP-201) |
| B2 money safety (steer §9) | NOT PASS (open) | steer §9 "Money safety (B2: open)"; RP-202 pending | RP-202 independent ST/RT proof | ST, RT (non-writers) |
| F0 exit (design §21, every receipt PASS) | NOT PASS | steer §8: 12 F0 sub-checks at 9 FAIL, 3 BLOCKED/UNKNOWN; RP-200 pending | RP-200 review of the 12 receipts; design §21 receipt list | engineering receipts, research review |
| MG-1096 (F20-c first offline song and latency on the pop slice; design §20 "Pilot GO ... MG-1096 recorded pass") | NOT PASS | origin/round8/integ a6314cbee `.autonomy/ledger.json`: evidence [] | engineering gate record of MG-1096 | engineering lead |
| Design review: ST PASS | BLOCKED | ST = L2 statistics reviewer session, not yet named (design §22, §23 L2) | ST PASS packet (design §25) and RP-190 lock-readiness.md §3 ticks | ST session |
| Design review: RP-196 50-line non-writer PASS | NOT PASS | research ledger RP-196 pending | RP-196 table, 50/50 PASS with citations | non-writer reviewers |
| RP-190 design lock | NOT PASS | research ledger pending; RP-190 record: A3 NOT MET (steer G2/G3 values, DN-1/DN-2), A7 BLOCKED | RP-190 lock-readiness.md with all items MET, then H1 | PM/owner ruling, ST, research |
| RP-197 Q9 reference provenance | NOT PASS | research ledger pending | RP-197 rule text hash, Q9R PASS | Q9R, eng MG-1145 |
| RP-198 Q10 lineage and multiset | NOT PASS | research ledger pending | RP-198 record | research, eng |
| RP-199 Q11 window outcome rule | NOT PASS | research ledger pending | RP-199 record | research |
| RP-200 F0 receipt reviews | NOT PASS | research ledger pending | RP-200 record | research |
| RP-201 B1 closure | NOT PASS | research ledger pending | RP-201 record | research, ST, RT |
| RP-202 B2 proof | NOT PASS | research ledger pending | RP-202 record | ST, RT |

PASS rows: **0 of 13**. No row is shown as PASS.

## 3. Owner literals in registration v3 (P4)

Comparison as RP-190 SC-004 (b136 text after "Lk = ", wrapped lines joined, `**` and table pipes removed), run on the v3
blob at 0f22c0c34 with `python -I` from a scratch folder.

| Literal | Full b136 line found in v3 | Body without the "; recorded 2026-12-10 18:19 EST" tail found | Where in v3 | Difference |
|---|---|---|---|---|
| L2 | no | yes | §13 "Legacy choices inlined" | tail missing; v3 puts "(owner 18:19, verbatim)" before the literal and continues with research's reading in brackets |
| L3 | no | yes | §13 | tail missing |
| L6 | no | yes | §13 | tail missing; the 18:23 confirmation follows |

Differences: 3 (the same omitted tail in each). The design v6.6 §23 cells carry the full lines (RP-190 §4). Fix: RN-3.

## 4. b141 §14 gap closure (P2)

| b141 §14 item | Status | Where |
|---|---|---|
| 1. "120 is unreachable" at X 60, r 2 | closed | v3 §5 l.156 "120 pairs need U_dev <= 1,102,941"; design §14 |
| 2. No content-refusal row in §11 | closed | v3 §7 table l.216 (song level, assigned-policy failure, Q = 0, no repair); design §11 |
| 3. Onset rule has no Q item | closed | v3 §4 Q5 l.91 (onset rule inside Q5); design §4, §6.1 |
| 4. 16U_dev forms vs 2sU_dev | closed | v3 l.151, l.164, l.193 carry "2sU_dev (= 16U_dev at s = 8)"; design b145-P4 self-check |
| 5. H1 vs F0b-4 order; no deviation-log format | closed | v3 §6 step 2 (H1 before F0b-4 price receipt, RD); v3 §10 deviation log fields; design §23b |
| Not placed: legacy owner choices 1, 2, 3, 6-11 | closed | v3 §13 "Legacy choices inlined" (L1, L2, L3, L6, L7-L11) |
| Not placed: Q1-Q8 definitions and edge rules | closed | v3 §4 Q1-Q8 inlined (l.80-102) |
| Not placed: GEN per-role tool list | closed by reference | v3 §15 item 2 (census output, fixed in H2) |
| Not placed: the grammar | closed by reference | v3 §15 item 1 (written and hashed at lock) |
| Not placed: engineering prerequisites §20 and §25 pass conditions | closed by reference | v3 §15 item 6 (cited, not restated; reviewer packets) |
| Not placed: glossary §26 terms used without definition | **open** | v3 has no glossary pointer; RN-4 |

Open: 1 (glossary). Next actor: the registration writer after the review.

## 5. Owner lines (P5)

Owner authority (CR-31): 

The line above is the only blank owner line: it waits for the owner's separate authority for registration, the dated
400 USD cap, the study key and publication (CR-31). Every other owner value in the package is a b136 literal (design §23,
v3 §13). Blank owner cells elsewhere in this sheet: 0.

## 6. What is left (blocked tasks)

- Final package text and H1 citation: after RP-190 locks (DN-1/DN-2 ruling, ST PASS, RP-196 PASS) and the predecessors
  above pass (T009).
- Owner authority line: owner, CR-31 (T010).
- Commit of this sheet and the notes: research lead (T011).
