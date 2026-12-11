# B103 part 2 (13.R12, final): endpoint closures, coverage index, research residuals

Doc-only research agent, Thu 2026-12-10 ~14:50 EST, research/paper at 95e7d708d. Nothing was built, run, sent, spent,
committed, or edited outside this new file. Outcome-blind: no RC1 or exploratory result file, cells.jsonl or
MidiGenesis-out content was read. Of the rulings file, only §79 and §83-§92 were read, by line range. No holdout path
was opened, listed or searched. Labels: **V** verified in the named file or commit; **R** reported by the lead, a ruling
or R11, not re-executed; **I** this file's interpretation or proposal; **U** unknown.

Inputs: R11 = `C:/GIT/MidiGenesis-tmp/r6/r11.md` §4, §7, §8, §11, §13.5, §13.8; R9 §2.2/§2.4 (same folder); b102 part 2;
b98 parts 1 and 4; b101; b76 (README, r19-32); b80; b11; `docs/lab/paper/ledger.json`; engineering F0 matrix
`C:/GIT/MidiGenesis-tmp/steer-r8-eng-input.md` §7 (lines 240-256); steer.md at origin/round8/integ 570b2ce29 (lines
2728-2749). Numbering follows the brief (items 4, 5, 6).

## 4. Endpoint and design closures (R11 §4 M1-M13, §11 rows Q9/Q10/Q11, F0, writer isolation)

Status for every row: **open**. Text exists in b98 (V), but R11 §4 requires a corrected v6, a PASS from a reviewer who
is not the writer, and the citations. Text closure is not empirical qualification (R). Each row names what closes it
and who owns it. Gate meanings: F = endpoint freeze, X = F0 exit, P = pilot GO.

### 4.1 Q9, Q10, Q11 (R11 §11: "fairness/calibration or fixed fallback, lineage/instrument negatives")
| Item | Rule now (V b98) | Gap (R11 / b101) | Closes it (I) | Owner | Gate |
|---|---|---|---|---|---|
| Q9 reference provenance | R = frozen synthetic list (path, sha256, track, role) of the MG-060 reference, dev fixtures and planted positives; ids resolved by content hash (part 4 §1.1) | b101 M2: R is engine output, so 9c can in practice fail only GEN | (1) R list hash in the protocol, with each entry's producing build and generator recorded; (2) R excludes any material the frozen GEN tools can emit over their **full** declared parameter space, shown by an exhaustive or bounded enumeration receipt, not the 9d sample; (3) the calibration negatives include GEN-tool outputs; (4) sensitivity row "9c failures that replay from a GEN tool call" pre-specified | research (rule, expected values), lead (enumeration, oracle), Q9 calibration reviewer blind to arms | F |
| Q9 fairness or fallback | 9a/9b in Q; 9c thresholds k_e 16, k_n 24, 50% coverage; 9d screen; fallback 9c descriptive (part 4 §1.5-1.9) | R11: "uniform descriptive 9c fallback before freeze if fairness unproven" | Either a reviewer PASS on the calibration (0/100 false fails on disjoint negatives, all planted positives fail, both-arm fixture verdicts hashed), or the owner fixes the fallback for every cell before registration. No choice after arm data | calibration reviewer, owner | F |
| Q10 lineage | 5 origins + unattributed status, sidecar, NE5' multiset rebuild, 13 + 7 fixtures (part 4 §2) | b101 M3: instrument failures scale with GEN's record count | Frozen classifier: **model-caused** (the NE5' rebuild from raw logs also fails) versus **instrument-caused** (the rebuild succeeds but the sidecar or log disagrees, or a record is missing or corrupt with an intact answer). Instrument failures are reported per arm. A pilot instrument-failure count of 1 or more is no-go (R11 §4 G2). Instrument-excluded estimate as a named sensitivity. Planted fixtures for each class | research (rule), lead (NE5', sidecar), oracle reviewer | F, X |
| Q11 | Uniform Q1..Q11 (A); B (Q11 descriptive) only by the owner for every cell at F0 exit (part 4 §3) | R11 §4: "uniform Q11 or prospectively fixed variant, no per-song choice" | Wire-result schema qualified on the candidate build (eng §7 row "Q11 window outcome + wire linkage": FAIL, V), with the missing or truncated negatives failing; otherwise owner's B words before registration | lead, owner | X |

### 4.2 Classification, missingness, tuning symmetry, exposure, isolation, fallback, model and price
| Item | Closing rule (I unless marked) | Evidence that closes it | Owner | Gate |
|---|---|---|---|---|
| Stop classification (v5 §11; b101 M4) | Keep v5 §11's classes (V). Add: a latency-caused deadline (median call time above a frozen bound) is provider-side; a key or spend refusal mid-song is impossible by the start rule (key room ≥ reserved remainder + 2U); "provider-side stops as administrative missing with bounds" is the first sensitivity, shown beside the primary with counts per arm | Frozen class table by hash; planted logs for each class (refusal, 429, 5xx, timeout after send, uncertain dispatch, deadline) giving the expected class | research, lead | F |
| Missingness (v5 §17) | Started and failed = Q 0; unstarted = administrative missing with worst and best bounds and intended, attempted and evaluable denominators (V). Add the M4 key-headroom bound and the administrative category for blocks of 10 pairs not begun (R11 §13.5: up to 8 unused with an even-pair alternative, else up to 9; stated, never rounded up) | Bounds computed on planted missing patterns by two implementations | research, statistics reviewer | F |
| Tuning symmetry (b101 M7) | Both arms' texts come from one template. Every prompt, schema and adapter change per arm during F0 is logged with the dev brief that led to it. Arm-specific revisions are capped at an equal number, frozen before the pilot, and the counts are disclosed | Change log per arm (hash chain), count table, frozen template hash | lead (log), research (review) | X |
| Exposure (b101 M6) | For each owner choice (V3-2, V4-2, V4-3, Q9 fallback, F16 8-bar rule, extension option), record with an EST timestamp whether RC1 or exploratory results had been seen; freeze as many as possible before T6; disclose in the protocol and manuscript | Exposure log committed before each choice; R-13/R-28 outcome-access log (register) | PM, research | F |
| Workspace isolation (b101 M8) | One fresh workspace per cell, with a hashed empty directory listing before start; engine caches cleared or per-cell; planted case in the F0a-1 census where the prior cell's candidate exists and must be unreadable; workspace path and hash logged per cell | Census report with the planted case; per-cell log fields in the dry run | lead | X |
| Fallback | Announced fallback = `native_autonomous` (does not qualify); silent fallback = `silent_fallback` plus a product defect (V part 4 §2.1); the study route has no offline fill (v5 §9 row 15). Q11 fails a window whose accepted answer is offline material (V part 4 §3) | Planted fixtures 5 and 6 of part 4 §2.4 pass on NE5' | lead, oracle reviewer | X |
| Model change | Model id and dated snapshot pinned in the protocol (v5 §9 row 1, pending owner choice 6). Any provider deprecation, alias move or id change before the main set ends stops dispatch; no substitution; completed pairs are kept and the rest is administrative missing; a new model is a new prospective design | Protocol field plus a driver check refusing an id mismatch (planted) | lead, owner | X, P |
| Price change | Prices dated in F0b-4 (official list, not a live call). Before each 10-pair block, the driver re-checks the dated price file against the protocol; a rise recomputes the reservation U only downward in n (fewer blocks), never a lower C or changed N/tools; an unknown price is no-send (R11 §4 B2 "unknown/rising price"). Contingency must be reserved inside the total, not discovered after billing (R11 §4) | Price file hash per block; planted rising and unknown price cases in NE6' | lead, ST/RT | X |
| Writer isolation (v5 §3.1; R11 §11) | Writer inputs limited to grammar, F16 form table and originality rules; restricted custody of inputs, hashes, transcript, tool and file-access log; no outputs; seal and order; overlap attestation; no raw materials to the PM (R11 §4) | Input list hash, access log, seal record, L-10 overlap reports (with P1/P2/P5 pools and P3 seeds added, b102 2.6.7) | custodian, research | seal, P |

### 4.3 The 12 F0 sub-checks (eng §7, `steer-r8-eng-input.md`:244-255; V status as reported)
R9/R11's "0 PASS / 9 FAIL / 3 BLOCKED-UNKNOWN" (R) counts these 12 rows. The 13th row of the same table (MG-1096 pop
milestone, line 256, FAIL) is a pilot prerequisite outside the 12 (I, by the count). Research acceptance per row:
| # | Sub-check | Status | Closes it (exact receipt) |
|---|---|---|---|
| 1 | GEN census within limits, pins, no leakage | FAIL | Census JSON per role with schema and description hashes, handler digests, optional and union counts on the serialized request; planted over-cap, hidden-state, write-capable and prior-cell-state (4.2) tools refused; research review PASS |
| 2 | Context injection (key, meter, start bar) | FAIL | Adapter test log: planted D-minor window yields D-minor output; tempo and seed bound; replay identical |
| 3 | P+/GEN parity F1-F5 + 13.R7 cases | FAIL | MG-1133 spec and ctest log: spy counts, identical bytes for the fixed prompt, facts, check and repair; P+ no-tools spy; tuning-symmetry log (4.2) |
| 4 | N = 3 including the final turn | FAIL | never_ends gives exactly 3 sends; last-capacity refusal; no N+1 (MG-1101/1133 test) |
| 5 | MG-1101 provider conformance | BLOCKED-UNKNOWN | Dated official contract for the pinned API/SDK version plus the offline serialized-payload test, or the owner-authorised P-A/P-B probe receipt (≤0.01, R11 §8); MG-1101 pass alone does not close it |
| 6 | Song cap U, reserve before every send | FAIL | MG-1127 ctest + wire.jsonl: crossing refused before send; next song unaffected; cap exact and one micro short (R11 §4 B2) |
| 7 | Pair reservation 2U, survives crashes | FAIL | NE6' journal tests: kill child mid-pair, crash before/after reserve and send, restart with unique ids, two-process contention for the last 2U |
| 8 | Uncertain hold, no resend | BLOCKED-UNKNOWN | MG-1079 (or PB-36) scope settled in a spec; journal shows hold, settle exactly once, never freed or resent without definitive reconciliation |
| 9 | Tokenizer bound E ≥ billed | BLOCKED-UNKNOWN | Offline report over a recorded-usage corpus (cost fields only, 5.3 of b102 rules): E ≥ billed on every row, with the margin; actual E_avail used (R11 M13) |
| 10 | Q10 sidecar + NE5' checker | FAIL | Checker report on the 13 + 7 planted cases and the 4.1 instrument/model classes |
| 11 | Q11 window outcome + wire linkage | FAIL | result.json negatives (missing, truncated accepted answer) fail; 4.1 Q11 row |
| 12 | Halt whole song | FAIL | H1-H5 ctest: remaining windows `not_attempted`, Q = 0 |
F0 exit also needs the R7/v5 acceptance values (b98 part 1 §21 items 1-6, V): viable U with n_G ≥ 100 at a nondegenerate
C (or the owner's explicit 60-90), both arms Q = 1 on dev briefs through the independent oracle, Q9 frozen on synthetic
calibration only, and B1 (R11 §4: same ceiling pilot and main, d* grid reproduced by RT/ST, G1 ≤10% synthetic ordinary
cap-stops in **both** arms) and B2 closed. F0 PASS = eligible to request a pilot, never authorisation (V).

### 4.4 Method 8 frozen, method 10 independent
- **Method 8 frozen (V b11):** `scripts/experiments/stats.py:558-578` and `src/analysis/experiment_stats_proportion.cpp`
  compute plain phi (method 8) while labelled method 10. RC1 records keep their bytes; their text says "method 8
  (plain phi)" at T6 slots, never recomputed in place (I; rulings §34/§36 per b11, R).
- **Method 10 for the study (V v5 §16):** MG-1129 implements continuity-corrected phi with goldens.
- **How independence is shown (I):** (1) two implementations by different authors with no shared code: MG-1129 (C++,
  engineering) and research's `b98/stats_r8.py`; (2) both match the printed Newcombe 1998 **Table III** values to four
  digits on 17 of 18 rows; row (1, 97, 1, 1) is excluded as a print slip (V b11); (3) six-decimal goldens where 8 and 10
  differ (b98 part 2 §1, V) agree between the two implementations; (4) margin-zero and degenerate tables planted; (5) the
  statistics reviewer re-derives them without seeing either code (v5 §22). Method 8 remains a named sensitivity (v5 §18).

## 5. Coverage

### 5.1 Is there one living index? No (V)
- Searched `docs/lab` on research/paper (grep for "281", "living index", "coverage index", "residual index", "scope
  index") and the file list of origin/round8/integ `docs/lab/engineering/rounds/round8/`: no file holds the 281 source
  rows with their dispositions. The 281 sum (64 + 10 + 26 + 40 + 7 + 102 + 32) exists only as arithmetic in R9/R11 (V).
  b102 part 2 gives research **group totals**, not a row-level index (R11 §13.5 says the same).
- **Proposal (I):** one engineering-owned file, single writer the lead (the R8 ledger rules: no competing ledger, no new
  ids): `docs/lab/engineering/rounds/round8/coverage-index.tsv` on round8/integ, moving with the Round 8 merge. Research
  supplies its rows (R19 40, register 102, b101 32 plus overlays) as a TSV fragment by message; it never writes the file.
- **Rows:** 281 primary rows (one per source handle; split children 1a/1b, 31a/b, 33a/b as their own rows, alias rows
  22/25 and 60/62 pointing at one primary) plus **50 overlay rows**: b102 part 1's 48 scored findings (32 b101, 10 b82,
  6 b89 inherited) and 2 unscored notes, kept apart from the 281 (R11 §13.5: 46 accept / 2 counter, scored rows only).
- **Columns:** `row_key` (stable, e.g. `R9-12.5.3:31a`, `R19-10`, `REG:L-11`, `B101:M7`), `source_set`, `source_ref`
  (file:line at a sha), `split_of`, `alias_of`, `overlay` (yes/no), `title`, `target` (MG id, RP id, R19 home, register
  row or "none"), `acceptance` (AC text or its file:line), `disposition` (A, AC, N, RP, B, D, S, merge, keep, defer, close,
  drop), `owner`, `authority` (owner words with EST time, or ruling §), `evidence` (path@sha or "none yet"), `status`
  (open, drafted, blocked, pass, moot), `protected_start` (the gate or blocker it may not start before), `notes`.
- **Checks (I):** 281 primary + 50 overlay = 331 rows; every source handle exactly once as primary; every alias points to
  a primary; no `target` is an unallocated id; a validator counts per source set against R9's totals.

### 5.2 Named dispositions
| Handle | Disposition | Reason and closing evidence |
|---|---|---|
| R-02 (register: "guard source and zero-overlap check", moot) | **Reopen: merge into Q9 (R19-07, F0b-2)**, not close | v5 puts a scoped zero-overlap check back into the endpoint (Q9 9a/9b/9c, b98 part 1 §8, part 4 §1, V), so the register's premise "guards leave the endpoint" (b75:445-446) no longer holds for overlap. Guard *metrics* stay out of GEN (v5 §5, V). Closes with the 4.1 Q9 provenance and calibration receipts. Register totals become keep 77, merge 24, defer 1, close 0 (I) |
| R19-10 (claim-matrix patch) | **Keep inside R19-02/09** as an acceptance line, no id | Needs a new RP id first (b76 README, V); R11 §13.5: retain under 02/09. Closes when R19-02's slot fill shows the claim-matrix patch applied (or an id is allocated by the owner) |
| R19-21 (funding amendment and cap) | **Defer** | No new cap; B1/B2 open (R11 §4). Trigger: owner's dated cap and keys after F0 exit with B1/B2 closed |
| R19-37 (X06 documentation cut) | **Merge to MG-1099 + research keep (review)** | R11: mapping "doesn't eliminate research responsibility". Research AC: before the cut is recorded, research checks that its records survive byte-for-byte (paper ledger, rulings, frozen protocols, registration paths of `tools/ledger/repath.cpp`, deviation items) and signs a list. Evidence: the signed list at the cut's sha |
| RP-194 | **Proposal label, not allocated** (V: ledger.json has 181 records, no RP-194) | b76 README line 43 "Existing RP-194" is wrong; read "proposed RP-194". Allocation only by the owner's words |
| RP-190 | **Proposal label, not allocated** (V) | Register L-07 stays open; it does not block the study. Allocation only by the owner's words |

### 5.3 b76 register: stale wording and exact corrected text (I; for the register's next refresh, not applied here)
**O-07** (`r19-32-readiness-register.md`:67). Stale: it cites "protocol 6.7" (v3/v4 numbering; the rule is now v5 §11)
and could be read as settled by the RC1 paid-lane rule, which is lane-specific and does not carry into the new study
(R9 §2.2 held items, R). Corrected row:
> | O-07 | Definitive zero-token no-send refusal: at most one same-cell retry, only by a registered rule; attempt 1 kept and
> reported; no cap reset; uncertain or charged attempts never retried. The RC1 lane key-switch rule (CLAUDE.md 2026-12-10,
> rulings §87) does not settle this | owner | Owner's words with EST time; rule text in v5 §11 (b98 part 1) | No freeze (F) |
> open | b42:36; b75:756; b98 part 1 §11; R7 point 8 |

**Seal wording, O-08** (:68). Stale: "Seal the two amendments now, money later" predates F0; R11 §5 puts
C/U/kappa/N/tools/thresholds/deadline/contingency **before** the seal, and registration only after F0 exit. Corrected row:
> | O-08 | Seal amendments A and B only after F0 exit receipts and the owner's design choices (v5 §23), with C, U, kappa,
> N, tools, thresholds, deadline and contingency fixed in them; cap and keys are a separate owner decision after F0b-4 |
> owner | Owner's words; sealed amendment files with sha256 | No registration, no pilot send (P) | open | b42:37;
> b75:757; R11 §4-§5 |

**L-11** (:92). Stale: "salt revealed" at seal time would expose the order; the pool size and writer rule are older
than v5 §3.1 and R11 M11. Corrected row:
> | L-11 | Pool written by the isolated writer (v5 §3.1) as 150 core + 8 pilot + 20 reserve briefs from disjoint streams
> (R11 M11 figures, confirmed at F0a-2), replacements only before the seal; each brief hashed; salted order, seeds,
> order file and split hashed and sealed; the salt held by the custodian and revealed only after the main set ends |
> lead (custodian session) | Seal record with hashes and the writer's access log | No pilot (P) | blocked on O-03, R-01,
> F0a-2 | b75:347-354, 740; b98 part 1 §3.1; R11 §4 M11 |

Also at the refresh (b102 2.6, V): README "86 prerequisite rows" -> 102; NE5''/NE6''/NE7'' -> NE5'/NE6'/NE7'; L-10 adds P1/P2/P5
pools and P3 seeds; closeout receipts named "Receipt 1..4".

## 6. Research-owned residuals in R11 §13.5 (and the research part of the others)
| Residual | Research part (I) | Owner | Closing evidence | When |
|---|---|---|---|---|
| T25 reproduction labels | Define the label set used in R19-11 and the manuscript: `reproduced-same-host-W`, `reproduced-WSL-same-host`, `reproduced-independent-macOS` (only if independently verified), `patched` (separate, never pooled), `not_run: reason`, each with the tolerance T. MG-1094's product matrix is not a substitute (R9) | research (labels, wording), lead (contract, legs, EBR-007) | Label table committed; each receipt 3 leg carries exactly one label with the build sha and log hash | After T6 release, during receipt 3; the contract before X06 |
| Held E44 profiling (§79) | None in the record. Research only states in Slot D: "analysis-only rerun at the same 900 s bound timed out (rc=124) with no build load; no output" (V §79); E44-r2 class D final, own row, never pooled (V §87). Research reads the Round 8 diagnostic only to confirm it never touches the RC1 record | lead (Round 8 engineering diagnostic, offline, on a copy) | Diagnostic report labelled "diagnostic only, not RC1"; RC1 rows unchanged (hash check) | Round 8, after the experiments; no deadline |
| 11 corpus reruns | Write a proposal per rerun as a separate new-build study: question, source and manifest readiness, the frozen record it never replaces, stratified by build, never pooled with RC1 (R9 §2.2) | research (proposals), owner (ruling) | Proposals with manifests; owner's words per rerun | After X06 and source/manifest readiness; none before |
| row33a lawful FluidSynth packaging | Rights check of the exact library and SoundFont licences (primary sources, register entry); no bundle, no automatic install | research (rights note), lead (packaging) | Source-register entry with licence text locators | After X06 |
| row16 NEW-5, row26 R-11d, row34 OPP-10, row47 IDEA-10, row50 IDEA-13, row5 NEW-3 | None (engineering). Research reviews only where a claim cites them (REAPER host claims need the sandbox receipt; no live DAW pass inferred) | lead | Distinct residual or AC per R11 §13.5 | Per R11 homes |
| row52 IDEA-15 untrusted text boundary | Supply planted cases: model or tool text that reads as instructions, hidden reference material in tool output (links to Q9 9b case 10) | lead (B2), research (cases) | Planted case list hashed; boundary tests pass | With B2 |
| RC1 receipts 1-4 (R11 §11) | Receipt 1 stage 2 (refresh rows, add E44-r2 and P-line rows as post-RC1 Slot K, close b96 §10 unknowns); receipt 2 M-28, M-29, 20 placeholders; receipts 3 and 4 (b102 §4.1) | research, lead facts | As b102 §4.1 | After T6 release |
| REV-17 / A-D | Rerun citation, locator and count check on filled text; E44 in its own D row | independent reviewer | Filled text, named pin | After T6 |
| P lines in the record | P1 "optimised build 65bcd68d7 + p1-stream patch" label (§90-§92, V), P2, P3 rows as exploratory Slot K process lines; cost fields may scale F0b-4 only (b102 §5.3) | research | Slot K rows with build labels | At receipt 1 stage 2 |
| Owner-only listening (bounded) | Packet spec only; no effect claim from one listener | owner, research | O4 session record | After lane O and MG-1140 |

## Summary
- Q9/Q10/Q11 and the M-rows: rules drafted in b98; each now has a named closing receipt (GEN-free R list, instrument/model split, tuning log, exposure log, fresh workspaces, model and price stops). All open until v6 + non-writer PASS.
- The 12 F0 sub-checks are eng §7 rows 1-12 (9 FAIL, 3 BLOCKED-UNKNOWN), each with an exact receipt; MG-1096 is a 13th pilot row.
- Method 8 stays frozen in RC1 text; method 10 is shown independent by two codebases against Table III and six-decimal goldens.
- No living 281 index exists. Proposed: `docs/lab/engineering/rounds/round8/coverage-index.tsv`, lead as the only writer, 281 + 50 overlay rows, 16 columns.
- R-02 reopens into Q9; R19-10 kept under 02/09; R19-21 deferred; R19-37 merge + research review; RP-190/194 unallocated; corrected O-07, O-08 and L-11 text given.
- Research residuals: T25 labels, the E44 Slot D sentence (profiling is engineering, diagnostic only), corpus-rerun proposals after X06, FluidSynth rights, receipts 1-4.
