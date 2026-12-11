# b105 part 1: design v7.1 of the 400 USD study (GEN vs P+, F16)
Doc-only research text, CR-17, 2026-12-10 (EST). Writing or committing this file registers, seals, allocates and spends
nothing; its H1 status is given only by the H1 log line of §23a, never by this header. **v7.1 = v7.0 with the manifest roots
fixed by a stated rule, an RT roots-completeness check and three seed and authorship checks** (ruling §134 on
`agents-1210b/b194-v7.0-readiness.md` C1, N1, N2, N3; markers **[v7.1: b194-id]**; change list
`b105/part-1-v7.1-changes.md`; no owner cell, lock-block field or owner obligation changed). **v7.0 = v6.9 with the six actors v6.9 left unnamed now named**
(G-1..G-6 of the research lead's ruling §130 and its addendum, from `agents-1210b/b183-h1-worksheet-check.md`
4.2-4.8 and `agents-1210b/b178/h1-lock-values-v2.md`; markers **[v7.0: b183-Gn]**; change list
`b105/part-1-v7.0-changes.md`; no owner cell, lock-block field or owner obligation changed). **v6.9 = v6.8 with every q9-rule/q9-cases
reference pointing at the v3 files** (`q9-q11/q9-rule-v3.md`, `q9-q11/q9-cases-v3.md`; research lead's ruling
§127 on `agents-1210b/b169-v6.8-readiness.md` C1, N1, N3 and the b170 recheck in `q9-q11/q9-v3-changes.md`; markers **[v6.9: id]**; change list
`b105/part-1-v6.9-changes.md`). **v6.8 = v6.7 with the b164
readiness items fixed** (`agents-1210b/b164-v6.7-h1-readiness.md`: B1, B2, A1-A4, C1-C4 and the SE_r12 note; markers
**[v6.8: b164-id]**; change list `b105/part-1-v6.8-changes.md`). **v6.7 = v6.6 with the b158
readiness items fixed** (`agents-1210b/b158-v6.6-h1-readiness.md`: N1, N3, N4, N7, S4, r1-r3 here; N2, N5, N6 in the
registration; markers **[v6.7: b158-id]**) and the obligations research added to the owner's words listed for owner
sight as **OS-1..OS-9** (§23a) **[v6.7: b158-OS]**. Change list: `b105/part-1-v6.7-changes.md`. Earlier history is kept
by the marker ids below and in **Appendix Z, outside the H1 bytes** (§23a). Research's reversible defaults are marked
**(RD)**. **H1 bytes** are defined once, in §23a (byte rule). Outcome-blind: no run outcome, cells.jsonl, RC1 result or
MidiGenesis-out content read. A row closes only on its non-writer PASS (§25). Labels V, R, I, U as v6.1. Markers:
[v6: id]; [v6.1: RT-n] b110; [v6.2: N-n] b114; [v6.2: ST-n] b113 (ST-1 D1/D2; ST-2..4); [v6.3: id] DF, CT, ON, SR;
[v6.4: id] GM, ZM (b126); [v6.5: OL, b140-Fn, b141-n] (b140's F-numbers are finding ids, not the §23a formulas F1-F8);
[v6.6: b145-An, b145-P4, b149-E, b149-ST]; [v6.7: b158-N1, N3, N4, N7, S4, r1, r2, r3, OS]; [v6.8: b164-B1, B2, A1-A4,
C1-C4, SE]; [v6.9: b169-C1, b169-N1, b169-N3, b170-C52]; [v7.0: b183-G1, b183-G2, b183-G3,
b183-G4, b183-G5, b183-G6]; [v7.1: b194-C1, N1, N2, N3].
## 1. Question
- Owner's question, verbatim (V, b87:91-93): "On fresh original full-song briefs, does access to a fixed set of typed
  musical tools increase the probability of delivering independently qualified MIDI under equal maximum resources
  versus the same plan-only workflow?"
- **[v6: B1]** Estimand: **delta_Q = P(Q_GEN = 1) - P(Q_P+ = 1)** over the sealed brief population, paired by brief, where
  Q_a is the qualified-completion indicator (Q1..Q11 as frozen, §6) of the song produced by arm a's **complete assigned
  workflow**: its C, U, N, tool set, harness validation, repair policy, deadline and the §11 stop list. Every terminal
  stop, the ceiling included, scores Q = 0. This is the **at-cap quantity d\***, not the unstopped effect d; the paper
  says so. **[v6.1: RT-7, RT-8; v6.2: N4, ST-1, ST-2]** With t_a = arm a's realized terminal non-answer share (ceiling,
  deadline and F2 latency-timeout stops, §11 **[v6.5: b140-F12]**) on the analysed pairs' cells (§16), |d\* - d| <= max(t_GEN, t_P+) when stopped runs share
  the unstopped prefix (**the study's own lemma**, ST b113 **[v6.3: CT]**), provided no remaining-time or remaining-
  allowance value enters any request or harness rule before the stop (**D1**) and every deadline-caused halt, a request
  in flight at the deadline included, is booked as a deadline stop (**D2**); D3 (latency unchanged by the stop) is met
  by §11. **The bound is on the realized shares**, not population probabilities. G3 (§16) withholds categorical claims
  unless it is <= 0.10, below the 0.15 lower edge of the decision-useful difference. Two-sided.
- It is the effect of assigned access to typed in-app generation assistance over a strong plan-only comparator; not an
  MCP transport effect, not one tool's value, not musical quality. A null speaks only to this comparator and route.
- **[v6: m9, 82-M1, 82-M3]** Title: "Typed in-app musical generation assistance (fixed GEN set plus draft-safe reading)
  vs a strong plan-only comparator, under N = 3 requests per window attempt, on complete 32-bar four-role songs"; no
  "full songs"; no "MCP" unless MG-1135 passes; contrast label adds "GEN has additional song information on request".
## 2. P+ vs GEN
| Arm | Gets inside one window attempt |
|---|---|
| **P+** | No tools. After every draft answer the harness runs the ordinary validation (acceptance check, metric part off) and returns the full issue text (code, path, message, at most 20 lines, deterministic order) as a plain user turn; an accepted draft is final. At most N = 3 requests per attempt. |
| **GEN** **[v6: M1]** | P+ plus the per-role GEN set of §5 through the tool loop and draft-safe reading. The same harness validation runs after every draft answer, identical in text, order and acceptance semantics; it is **never a tool and never runs on partial drafts**; `window_check_draft` is not in GEN's set. Tool calls consume the same N requests. |

- **[v6: 82-M1]** At most N validations per attempt in both arms; counts per arm. Same fixed fact block in both (§23a);
  GEN reading disclosed. Not RDR. If GEN fails F0, keep the money. No native fill or repair, critique 0, no window subset.
## 3. Unit
- Unit = one fresh brief with one seed, run once per arm; Q per arm; pair by brief. Windows are never units.
- **[v6: M11]** One random sealed order of the evaluation pool; **core = the first n_G briefs**; extension blocks follow
  in that order; only the pilot stream is disjoint; replacements only before sealing. **[v6: m15, 82-m6]** Salt
  commitment (hash) in the H2 record (sealing follows H2, §23a) **[v6.7: b158-N4]**, salt revealed after the end record. Arm order rotates by a sealed rule; one
  worker. **[v6: M8]** Fresh isolated workspace per cell (scoped cache, hashed clean listing, prior candidates
  unreadable, stale or cross-arm receipts refused, path and hash logged).
### 3.1 Brief writer (owner, PM session ~13:3x EST 2026-12-10: "Yes, add it"; design only)
- One separate, isolated agent session writes the briefs from the frozen grammar (F0a-2); nobody else edits a brief.
  **[v6: M11]** Inputs: grammar, F16 table, originality rules, neutral instructions only; never tuning prompts, results,
  arm outputs, sealed sets, RC1 prompt lists or endpoint details. Transcript, access log and input hashes kept in a
  restricted store; a safe receipt is published; CU attests.
- **[v6: M11, 82-m7]** Pool = 150 evaluation + 8 pilot (disjoint stream) + 20 pre-seal rejection reserve = **178**, fixed
  before writing. The dev briefs of §21 item 2 come from a separate dev stream, never from these 178.
- **[v6.5: b140-F6] (RD)** **Dev-brief writer DW**: a second separate, isolated agent session, started after H1, writes
  the 8 dev-stream briefs from the same frozen grammar under every input rule above (never a design author, never the
  evaluation writer, never shown any evaluation brief; the evaluation writer is never shown a dev brief). Its own
  transcript, access log, input hashes and safe receipt; CU attests. H1 holds the **dev-stream rule** (count 8, grammar
  hash, writer DW, dev seed commitment hash); the dev brief ids and hashes go into the **dev-set log**, hashed before the
  first dev dispatch and carried into H2 (§21 item 2, §23a).
- **[v7.0: b183-G1]** **Grammar writer** = research. Research writes the brief grammar (F0a-2) before H1 from the F16
  table, the originality rules and §4 only (never tuning prompts, RC1 prompt lists or results, arm outputs, sealed sets
  or endpoint details), with its input list and input hashes logged; research writes no brief, and neither brief writer
  edits the grammar. RT, who wrote no part of the grammar, checks it against §4, the F16 table and the input rules of
  this section and records PASS or FAIL before H1; a FAIL is fixed by research and checked again before H1. The
  grammar file's sha256 is the lock-block field "grammar hash".
- **[v7.0: b183-G3]** **Dev seed**: 32 bytes from the operating system's cryptographic random source that fix every
  random choice DW makes from the grammar for the 8 dev-stream briefs, in dev-brief order. **Maker and holder** = the
  PM (as for the salt, §23 L3): the PM makes the seed before H1, logs the time, and shows it to nobody before DW starts.
  The lock-block field "dev seed commitment hash" = the lowercase hex sha256 of the 32 seed bytes. DW receives the
  seed as a listed input (its input hash logged). **Reveal**: the PM puts the seed in the H2 record; CU checks that its
  sha256 equals the lock-block value and DW's logged input hash. The committed seed is never re-drawn.
  **[v7.1: b194-N2]** DW receives the seed as a file of exactly the 32 raw bytes, never as hex text; DW's logged input
  hash, the lock-block value and CU's check are each the sha256 of those 32 raw bytes (a hex rendering in a log or
  record is decoded to the 32 bytes before hashing; the hex text itself is never hashed).
  **[v7.1: b194-N3]** The PM's seed log records exactly one draw (its EST time and its commitment). A second draw, for
  any reason, voids the seed and is disclosed: before H1, in the H1 record with both draw times and both commitments,
  after which the PM makes one replacement draw in a new seed log under this bullet (RD); after H1, as a deviation-log
  entry (§23b), the voided seed is never used for a dev brief and the §25 dev seed check is FAIL.
- Checks before sealing: copying check (no lyrics, titles or quoted melodies), artist-imitation check, grammar
  validation; a failed brief is replaced from the reserve before sealing, logged.
- **[v6.1: RT-23]** If the reserve runs out, the pilot stream is filled first (8 needed), then the evaluation pool is
  sealed short; the sealed evaluation count replaces 150 as the cap in §14 and §15, and the shortfall is disclosed. No
  brief is written after the reserve is used up.
- Sealing: each brief hashed; whole pool sealed in salted order before any pilot, and after the H2 hash (§23a).
- **[v6: m5, m6]** Limitation **L-brief** (§16 Limitations): Claude-written briefs may affect the arms differently;
  direction unknown. Isolation and one grammar limit contamination; they do not guarantee symmetry.
- **[v6: M9, M11; v6.2: N1]** The **H1** hash (§23a) precedes the writer's first input hash **and DW's first input hash
  [v6.5: b140-F6]**.
## 4. F16 form
- 4 roles, 4/4, 32 bars in 2-3 sections of 8 or 16 bars, 16 eight-bar windows written by the model.
- Initial state from the brief's structured fields alone; zero notes; no native chords, motifs or notes; brief-derived
  metadata declared as metadata and equal in both arms.
- **[v6: M12]** The frozen hard-requirement table (role -> track, channel, pitch range; section boundaries; required
  roles per section) appears **verbatim in the fixed system text of both arms** (§9 row 2).
- **[v6: M9; v6.1: RT-11; v6.3: ON; v6.5: OL]** 8-bar onset rule: **yes** (owner, 2026-12-10 17:50 EST, b136).
  Definition (b98 part 1 v5 §4, made exact, I): each aligned **onset span** j = 1..4 (bars 1-8, 9-16, 17-24, 25-32)
  has >= 1 note-on (velocity > 0, any role or channel) at a tick t, 32 x PPQ x (j - 1) <= t < 32 x PPQ x j (4/4); notes
  held from an earlier span do not count. One sentence states it in both arms' F16 text; NE5' checks it.
- **[v6.5: b140-F14, b141-3]** The onset rule is **part of Q5** (span; b98 part 4 §4 Q5 row "if kept": kept). It uses
  **raw ticks** (no quantisation, unlike Q7/Q9); PPQ = the SMF header division (an SMPTE division already fails Q3). It
  is a row of the **F16 hard-requirement table**, so the harness validation reports a violation as issue text **in both
  arms**, identically (§2, §9 rows 2, 5). One velocity-1 note in a span satisfies it; this is intended (the rule screens
  silent spans, not musical density). Fixtures: a note-on at 32 x PPQ x j - 1 counts for span j, not j + 1; a
  velocity-1 note satisfies its span; plus the v6.3 fixtures (§25 Endpoint).
- SysEx excluded; format 1; drums channel 10. One fresh original brief per pair; no copied songs, no artist imitation.
## 5. Tools
- GEN = curated per-role generation-assistance set (role-native harmony, melody, rhythm helpers that propose notes for
  the current window) plus draft-safe reading (glossary); no `metrics_catalog`, no `evaluate_*`, no validation tool
  **[v6: M1]**, no helper that ranks or filters by guard metrics (transitive handlers included).
- Caps per serialized request: <= 16 tools per role, 20 strict tools, 24 optional and 16 union-typed parameters.
- Read or propose only; no file, shell, network or project mutation; bound to the draft snapshot; deterministic on
  replay; stateless across cells **[v6: M8]**. GEN tools run locally; no provider-side priced tool is offered (any
  provider tool fee would enter B_ue, §13). **[v6: M12]** Helpers suggest; none enforces a constraint absent from the
  F16 table; no primary-oracle access. The F0a-1 census rejects planted over-cap schema, hidden-state, hidden-range,
  write-capable helpers and a readable prior-cell candidate **[v6: M8]**; no silent tool substitution after the freeze
  (the H1 lock, §26); the per-role subset fixed in H2 by the H1 census rule is logged, not a substitution **[v6.7: b158-N4]**.
- **[v6: M2]** Arm-neutral Q9 tool screen (§8) over the full finite enumerated parameter space where finite, otherwise a
  declared bounded domain plus independent collision controls; no exhaustiveness claim for continuous or unbounded seeds.
## 6. One endpoint
- Q = 1 iff Q1..Q11 all hold, every cell (A); **[v6.2: N1]** B (Q1..Q10, Q11 descriptive, every cell) iff the F0 exit
  receipt for Q11's wire schema is not PASS; rule in H1, outcome in H2; never a per-song mix.
- Q1-Q8 as v5 (edge rules: b98 part 4 §4); Q9 §8; Q10 §7; Q11 route-appropriate model-answer integrity (glossary).
  **[v6.8: b164-B2; v6.9: b169-C1, b169-N1, b169-N3]** Q9, Q10 and Q11 are decided by the six files `q9-rule-v3.md`,
  `q9-cases-v3.md`, `q10-rule-v2.md`,
  `q10-cases-v2.md`, `q11-rule-v2.md` and `q11-cases-v2.md` in `docs/lab/research-review-audit/agents-1210b/q9-q11/`,
  whose sha256 values are the lock-block fields "q9-rule hash" to "q11-cases hash" (§23a); these files decide Q9-Q11; a
  change after H1 is a new design; H2 holds only the F7 thresholds (with the Q9 branch they imply, §8), the
  reference-list hash and the Q11 variant.
  **[v6.9: b170-C52]** The builder rules of `q9-cases-v3.md` include, by reference, the C52 condition: the IOIs of RA
  events 2-8 plus the repeat gap (RA event 8 of one repetition to RA event 1 of the next) must sum to more than 16
  grid steps (b170 recheck, `q9-q11/q9-v3-changes.md`); it is checked with the other builder checks.
- An **initiated** song with missing output, receipt or log scores Q = 0; an uninitiated cell is administrative missing
  (§17). **[v6.5: b140-F15]** "Initiated" is the only boundary term: a cell is initiated iff its first request was
  dispatched and is not shown to be a definitive zero-cost no-send (m13, §11); a workspace without a send is not
  initiated. Any other boundary word in older text means initiated **[v6.6: b145-A12]**.
- **[v6.5: b141 "not placed"]** Q1-Q8 are inlined in §6.1 from their sources (b87 v4 §5.2, b98 part 4 §4).
### 6.1 Q1-Q8 as frozen (inlined from v4 b87-study400-design-v4.md:537-544 and edge rules b98/part-4-endpoint.md:195-207)
| Id | Check (v4 component) | Edge rules (b98 part 4 §4, with R7 additions) |
|---|---|---|
| Q1 | Run integrity: normal end record, no unresolved uncertain request, no ceiling stop | Unresolved uncertain request, ceiling stop, halt, missing end record: Q1 = 0. (b98's "registered zero-token retry" clause is void here: retry none, §11.) Q1 rests on driver receipts and hashes: independence limited. Planted log truncation, duplicate-line and missing-end-record fixtures. |
| Q2 | Export identity | Exactly one export; sha256 equals the recorded hash; zero bytes or second export: Q2 = 0. |
| Q3 | Independent SMF parse (MG-1037/1038 oracle) | Format 1 only (format 0 fails); any PPQ incl. not divisible by 4; SMPTE division fails; malformed events fail. Velocity-0 note-on = off; every note-on closed on the same channel and pitch before its track's EOT; unmatched on fails; orphan off reported, passes. Exactly one EOT per track, at or after the last event; nothing musical after EOT. At one tick on one channel/pitch, off before on is valid; on before off is read as the abutting pair, never a zero-length note. Any SysEx fails Q3; unexpected meta events fail Q3; parser inert. CC, program change, pitch bend allowed and ignored. |
| Q4 | Tempo and meter | Tick-0 tempo = round(60,000,000 / BPM) +-1 microsecond; identical duplicate tick-0 tempo passes (reported); any conflicting or later tempo fails. 4/4 at tick 0; any other time signature fails; key signature and markers ignored. |
| Q5 | Span (length) | E = 32 bars x 4 x PPQ. Note-on at or after E, or note-off after E, fails; rests and tail inside E allowed. **Onset rule (§4) part of Q5.** |
| Q6 | Roles and tracks | Role map from the sealed manifest (role -> track index, channel), not names. Drums on channel 10 only; other roles one distinct non-percussion channel each; a role over two tracks/channels fails; conductor track only tempo/meter. Extra empty tracks pass (reported); extra non-empty track fails; required role empty fails. |
| Q7 | Section coverage | Boundaries from the brief; a required role with zero onsets in a section where the requirement table marks it required fails; marker text reported only. |
| Q8 | Note validity | Same-pitch overlap on one track/channel fails (drums exempt); two same-pitch notes with the same onset fail; zero-length notes fail; velocity 1-127; pitches in the role range table; drums in the frozen GM table; overlap and dangling notes reported separately. |
Every row has a positive and a negative planted fixture with hand-computed values and a second implementation for Q3-Q8
and Q10 (b87-study400-design-v4.md:590, b98/part-4-endpoint.md:190-191). An initiated song with no export, result file or required log: Q = 0.
## 7. Lineage (Q10)
Five origins (`model_direct`, `model_selected_tool`, `deterministic_expansion`, `native_autonomous`, `silent_fallback`)
plus checker status **unattributed**; only the first three qualify. Product sidecar keyed by stable note id; NE5'
rebuilds the final SMF multiset independently.
- **[v6: M3, 82-M8]** Each Q10/Q11 failure is **model-caused** or **instrument-caused** by a frozen rule (instrument =
  NE5' rebuilds from raw logs but the sidecar or a wire field disagrees or is missing); per-arm counts; any pilot
  instrument failure = no-go (§12); primary keeps Q = 0; instrument-excluded estimate is a sensitivity (§18).
  **[v6.8: b164-C4]** The frozen rule is q10-rule-v2 §6 and q11-rule-v2 §8 (§6): a missing wire record is
  instrument-caused; an exporter defect is model-caused with a product-defect flag; their labels `ambiguous`, instrument
  flag and `halt` are scoring and reporting classes that add no no-go beyond G2 (§12) and §11/§17; ambiguous counts as
  instrument only in the §18 instrument-excluded estimate.
## 8. Leakage (Q9)
"No scoped reference overlap or injection under the registered rule": 9a empty initial state, 9b no injected reference,
9c overlap alarm against a frozen reference list, 9d arm-neutral tool screen (§5). Never "original" or copyright clearance.
- **[v6: M2]** R holds only synthetic references built independently of GEN handler outputs (provenance in the
  calibration report). If 9c fairness cannot be shown before H2 (where the 9c thresholds are frozen, §21 item 4), 9c is
  descriptive in both arms, 9a/9b hard, recorded in H2 before the seal and the pilot **[v6.7: b158-N4]**. Fairness shown
  = Q9R PASS on Q9-1, Q9-2 and Q9-3 of q9-rule-v3 recorded before H2; otherwise the fallback applies automatically, with
  no choice and no owner words (q9-rule-v3 §12) **[v6.8: b164-C1]**. The 9d screen runs on the final binary before H2,
  and R_inj's MG-060 row is that binary's output, hashed into the reference list before the screen (q9-rule-v3 §2, §9)
  **[v6.8: b164-C2; v6.9: b169-C1]**. Replay-confirmed GEN-tool coincidences reported separately, never reclassified. **[v6: m11]** 9c
  thresholds are starting values; the log names which may move and which way; frozen in H2 on synthetic calibration.
## 9. Matched resources (19 rows)
| # | Resource | v6.2 rule |
|---|---|---|
| 1 | Model, id, effort, sampling, thinking | identical (legacy L6, §23) **[v6.6: b145-A1, b149-E]**: newest Opus, exact model id = the ⟨LOCK⟩ field "model id" (§23a); **effort = medium, set explicitly in every request of both arms** (never left to the API default); **adaptive thinking in both arms** (b149: thinking cannot be switched off on that model); sampling fields byte-identical in both arms' request template (hash in H2). The F0b-5 documentation receipt confirms, for the pinned id, the effort parameter, the value medium and the thinking mode; not confirmed = no-go |
| 2 | System text, facts, rules, schema | fixed portions byte-identical except the tool list and one quoted GEN sentence; **[v6: M12]** the F16 table verbatim in both |
| 3 | Song facts at window start | fixed fact block from §23a; fixed portions byte-equal, state-dependent portions same code, sha256 logged; **[v6.2: ST-1]** no elapsed or remaining time and no remaining C or token allowance in any fact block, issue text or harness rule (D1) |
| 4 | Initial state | identical, brief-only, note-empty |
| 5 | Validation diagnostics | identical full issue text; no tool-only oracle or hidden budget in issue or provider text |
| 6 | Checks inside an attempt | **[v6: M1]** harness validation after every draft in both arms; accept-on-check identical |
| 7 | Repairs | 2 answer-defect repairs in both; **[v6: C-11]** previous-draft policy per §23a, identical repair payload shape |
| 8 | Max output tokens per request | 3000 in both |
| 9-10 | Cumulative output/input tokens per song | **[v6.2: N3]** formula F4 (§23a): output 16 x 3N x 3000 (432,000 at N = 3); input = sum of the proven per-request input bounds at maximum size; backstops, never bind before C (§11) |
| 11 | Requests | N per attempt incl. terminal; **[v6.1: RT-19]** <= 3N per window; **[v6: N4]** 144 per song at N = 3 (= 16 x 3N, a backstop, §10) |
| 12 | Wall clock per song | **[v6: M4; v6.2: N3]** one deadline by formula F1 (§23a); tool and harness time count |
| 13 | USD per song | **[v6: B2]** C (allowance, B_ue units incl. fees) enforced; reservation and n_G from U (§13-14) |
| 14, 15, 19 | Critique; native fill; workers | 0; none; 1 |
| 16 | Final pipeline and oracle | same code path and commit; oracle independent (NE5') |
| 17 | Stops, retries, uncertain | **[v6: m3, m16]** §11 list; retry none; no resend of uncertain |
| 18 | Order and cache | balanced rotation; cost with and without cache credit |
## 10. Request and repair
- N = 3 requests per attempt, terminal request included; initial attempt plus at most 2 repairs per window; no dummy
  calls. A repair follows an **answer defect** only: unparsable, ingest-rejected, truncated, malformed terminal answer,
  invalid final, or **[v6.1: RT-6]** the attempt's N requests used without an accepted draft.
- **[v6.1: RT-17]** A validation rejection returns its issue text inside the same attempt as the next request's user
  turn; it is neither a repair nor a defect. Only N used without an accepted draft (or a listed defect on the terminal
  request) makes the attempt an answer defect.
- **[v6.1: RT-6]** N used inside an attempt = answer defect (repairable; assigned-policy failure when repairs are
  exhausted), never a ceiling stop. The per-song cap 16 x 3N equals the sum of window maxima, so it cannot bind before
  the windows end: it is a fail-closed backstop whose trip is a **driver fault** (Q = 0 if initiated; §17 count), as
  are the F4 token caps **[v6.2: N3]**. Fixtures: one attempt exhausting N; planted counter faults tripping the request
  backstop and F4. **[v6.2: N7]** GEN's tool calls compete with drafts for N; N-exhausted attempts per arm (§16, L-N).
- **[v6: M9; v6.1: RT-11; v6.5: OL]** Valid model content refusal = **assigned-policy failure, Q = 0, no repair**
  (owner, 2026-12-10 17:50 EST, b136). **[v6.5: b140-F10]** A **content refusal** is only the pinned API's refusal
  signal on a response (stop_reason = "refusal" in the API/SDK version pinned at H2, confirmed by the F0b-5 documentation
  receipt; the §11 row). Refusal-like text without that signal is never a refusal: it is classed by the answer-defect
  list above (unparsable, malformed terminal answer, invalid final) and is repairable. Fixtures: a response with the
  pinned refusal signal stops the song with Q = 0 and no repair; refusal-like text without the signal goes to the repair
  path. **[v6: m16]** Any §11 terminal stop halts the song (remaining windows `not_attempted`); one stop list only.
- MG-1101 terminal request with tool history: BLOCKED until provider-contract proof for the pinned API/SDK and an
  offline serialized-payload test; a terminal answer that calls a tool is an invalid final. No N+1.
- **[v6: N4; v6.1: RT-1, RT-19; v6.2: N1; v6.5: OL]** **N = 3** (both arms; owner, 2026-12-10 17:50 EST, b136). After H1 a
  change is a new design. (The pre-H1 N = 4 consequences are in Appendix Z.)
## 11. Operational stops
**[v6: m16; v6.1: RT-4, RT-6, RT-8; v6.5: b140-F1, F9, F10, F11, F12, F20]** One terminal-stop list, the same in both
arms. Song-level stops end one cell; block-level halts end the running block; **study-level halts** end the running
block and the study (no later block of any kind starts; the core is analysed as registered, §14 RT-15); a **billing
pause** suspends dispatch without a halt.

| Stop | Level | Class | Counts as |
|---|---|---|---|
| Ceiling: C (row 13) **[v6.2: N3]** | song | terminal non-answer | Q = 0; per arm; in t_a (G1-G3) |
| Deadline F1 (row 12), incl. a request in flight when it passes, never booked "timeout after send" **[v6.2: ST-1 D2]** | song | terminal non-answer | Q = 0; per arm; in t_a (G1-G3) |
| Per-request latency over F2 after send **[v6.5: b140-F12]** | song | terminal non-answer (latency timeout) | Q = 0 if initiated; per arm; in t_a, G2(a) and G3 (i)-(ii); counted separately; no resend |
| Answer defects exhaust repairs | song | assigned-policy failure | Q = 0 |
| Content refusal: pinned refusal signal (§10) **[v6.5: b140-F10, b141-2; owner 17:50]** | song | assigned-policy failure | Q = 0, no repair; per-arm count |
| Request backstop or F4 token-cap trip (§10) | song | driver fault | Q = 0 if initiated; §17 count |
| Transport failure or 5xx after send | song | provider-side | Q = 0 if initiated; sensitivity (§18); G3 (iii); no resend |
| HTTP 429 (rate limit) on a sent request **[v6.5: b140-F11]** | song | provider-side (rate limit) | Q = 0 if initiated; per-arm count; G3 (iii); sensitivity (§18); no resend, no key switch |
| Uncertain dispatch | song | held | reservation held until reconciled; never resent; Q = 0 |
| Provider spend or key refusal; provider outage (defined below) | block | provider-side | in-flight cell Q = 0 (sensitivity); uninitiated cells admin. missing; never rerun **[v6.3: SR]**; no later block until the F20 rule (refusal) or the outage restart rule (outage) below **[v6.6: b145-A9]** |
| External lane block | block | administrative halt | in-flight cell Q = 0; uninitiated cells admin. missing |
| Billing pause past T_pause **[v6.5: b140-F2; v6.6: b145-A11]** | study | administrative halt | as the block row; no later block; in the dev phase F0b-2/3 BLOCKED, not FAIL (§13) |
| Study cancel (defined below) **[v6.5: b140-F9]** | study | administrative halt | as the block row; no later block |
| Any draw on X: pricing-table error found by check (i) or (ii) of §13 **[v6.5: b140-F1; v6.6: b145-A15] (RD)** | study | administrative halt | as the block row; no later block; X drawn, disclosed |
| Journal unreadable or inconsistent on replay (§13 journal lock) **[v6.7: RP-202-P3] (RD)** | study | administrative halt | as the block row; no later block; nothing sent after the failed replay |
| m17 price or cap change invalidating U or kappa **[v6.5: b140-F1] (RD)** | study | administrative halt | as the block row; no later block; no restart at a new kappa or U |

- **[v6.1: RT-4]** A key or spend refusal is provider-side whether it falls before or inside a block. A cell whose first
  request is refused with definitive zero-cost no-send evidence (m13) is not initiated (administrative missing); any
  other refused cell is initiated. A halted block is reported **truncated**, never resumed and never refilled; its
  uninitiated pairs stay administrative missing (§17). Later blocks start only under the §13 start rule and never after
  a study-level halt.
- **[v6.3: SR; v6.5: OL]** Retry = **none**, pilot and main; spend or key refusal = **stop, no key-switch rerun** (owner,
  2026-12-10 17:50 EST, b136). In the study lane (pilot, dev, core, extension) a spend or key refusal is always this stop:
  block truncated, cell **never rerun on any key**; the per-lane rule's same-cell rerun (owner 7A, 12-10 14:58 EST) is
  for exploratory lanes only (b121 item 9). Lane rules never authorise a rerun of a study cell.
- **[v6.5: b140-F20] (RD)** **One study key.** After a spend or key refusal no block starts until the owner raises that
  key's limit (logged with time and the facts seen, §23 exposure field); a change to another key is a new design.
- **[v6: m13; v6.5: b140-F15]** "Definitive zero-cost no-send" = documented error class + absent or zero usage +
  transport receipt + reconciliation; an HTTP code alone is not enough; else held. The **reconciler** sees no arm label
  and no Q field (cell id, request log and usage only), and each decision is logged with its inputs.
- **[v6.5: b140-F9] (RD)** **Provider outage** := (a) a provider status-page incident for the pinned model or API whose
  logged interval covers the dispatch time, or (b) **k = 3** consecutive sent requests of the study lane (any cell, any
  arm) ending in transport failure or 5xx, decided by the driver script, never by a person. **[v6.6: b145-A10]** Branch
  (a) is read only by the driver script from the provider's machine-readable status feed named in the F0b-5
  documentation receipt (incident start and end times compared with the dispatch time, feed response hash logged); if
  no machine-readable feed exists, branch (a) is void and (b) alone defines an outage. Requests before the
  outage trigger keep their song-level class (no reclassification). **[v6.6: b145-A9] (RD)** **Outage restart rule**:
  after an outage halt the next block starts only when the driver script logs all of: at least 24 hours since the
  trigger; the status feed shows no open incident for the pinned model or API (void if branch (a) is void); the §13
  start rule and the headroom rule below hold. No probe request is sent for this. If these do not all hold within
  **T_pause = 168 hours** of the trigger, the outage becomes a **study-level halt**. **Study cancel** is allowed only for a non-outcome
  reason (rights, security, provider terms, owner unavailability for a logged decision), logged with who, when and the
  reason, by a person who has seen **no Q value and no per-arm count of any kind** (stop classes included) of the study
  cells **[v6.6: b145-A10]**. The GO packet's per-arm pilot stop shares (§12) go to the owner and the custodian only, so
  after the pilot neither may cancel; the PM, who receives the mechanical GO result and pooled status only, stays
  eligible. A cancel is reported with the facts seen. **Q is sealed**: NE5' is not run on core or extension cells, and no Q value or per-arm Q count is shown to
  anyone, before the last end record (core, or core plus extension). Operators and the custodian see stop classes only
  (§12 m14).
- **[v6.5: b140-F11] (RD)** **Pre-dispatch pacing** (not a retry; nothing is sent): before each request the driver waits
  until the provider's rate-limit headers from the last response show remaining request capacity >= 1 and remaining
  input and output token capacity >= the request's proven input bound and max_tokens. The wait counts in the F1 deadline
  (harness time) and is logged per arm. An F0b receipt (from the V pot, §13.3) shows the tier's limits exceed one
  worker's maximum request and token rate at **C_dev** (the largest C any later step can choose, §14.1), evaluated on
  the V responses' rate-limit headers once C_dev is logged and before the first dev dispatch; it is **re-evaluated
  before H2**: the limits read from the headers of the last dev-round response (dev rounds run at C_dev) must exceed one
  worker's maximum request and token rate at the chosen C; either evaluation failing = no-go **[v6.6: b145-A7; v6.7:
  b158-r3]**.
- **[v6: M4, 82-M4, 82-m4; v6.1: RT-16]** Before each block the verified key headroom on the study's key is
  **>= mU + kappa x H_unresolved** (m = 20, pilot 16, dev round 2s = 16 at U_dev **[v6.4: GM; v6.5: b141-4]**, V
  block V/U; H_unresolved = all held, unreconciled requests of every pot on the key); one worker; a dedicated key with
  no other spend (owner 7A per-lane keys, §93). Provider error is not claimed impossible. **[v6.2: N3]** Per-request
  latency threshold = F2 (fixed; never from remaining time, D1) plus an "unknown" class (no post hoc median rule). Per
  arm: latency, transport, 429, refusal, pacing wait, cancel, key-stop and double-halt counts.
## 12. Pilot
- **[v6: B1, C-07]** One 16-cell block (8 pairs) from the disjoint pilot stream at **the main study's C, U, N, tool set,
  deadline, repair and stop policies**; C is fixed at F0 exit by the §14.1 rule before the pilot, never from pilot data.
  Retry none. 16U is reserved from the 40 USD pilot pot before the first dispatch. **[v6.5: b140-F3]** The pilot pot
  also holds the verification pot **V = 5,000,000** (§13.3), spent before the dev phase, so the pilot block needs
  **16U + V <= 40,000,000, i.e. U <= 2,187,500** (V, b103 §1.6; recomputed `python -I`; earlier value in Appendix Z
  **[v6.7: b158-r1]**).
  **[v6.2: ST-4; v6.3: DF]** At the floor (U <= (360,000,000 - X - D)/200: 1,293,103 at X = 60,000,000, r = 2) the
  reserve is <= 20,689,648 and the idle remainder after V is >= 14,310,352; it stays unspent, never
  moved to E_avail, D or X, never pooled.
- **[v6: m3]** v5's retry variant b (C_p = 2.00 with four retry attempts) is deleted.
- Every initiated attempt counts (settled plus held); per-assigned-cell means divide by 8 per arm.
- **[v6: B1, 82-X1; v6.1: RT-8, RT-9]** G2 no-go, each on all 16 initiated cells (no exclusion, no retry; (a) differs from steer §8, OS-8, §23a): (a) **3 or
  more of 8** songs in **either** arm end in a terminal non-answer stop (ceiling, deadline or F2 latency timeout **[v6.5: b140-F12]**; the OC
  figures below are functions of the per-song stop rate p and are unchanged); (b) **[v6: M3]** any
  instrument failure; (c) pooled qualified count outside **2..14 of 16** (stopped and instrument cells count Q = 0).
  OC of (a), per-song stop rate p, both arms at p [v6.2: ST-4] (V, b113 §1-2), P(no-go by (a)) v6 2+ / v6.1 3+ /
  P(G1 and G2(a) both GO): p 0.05: 0.111 / 0.012 / 0.896; p 0.10: 0.339 / 0.075 / 0.366; p 0.15: 0.568 / 0.199 /
  0.056; p 0.25: 0.865 / 0.540 / 0.000 (joint assumes G1's synthetic rate equals the pilot rate). G1 does most of the
  screening: at p = 0.10 it alone ends the design about 60% of the time (P(G1 pass) 0.396). Why 3+: at p = 0.10 the 2+
  rule ended the design 34% of the time; 3+ cuts that to 7.5% and still ends 54% of pilots in no-go at p = 0.25 [v6.2a: b120; v6.3: CT] (both arms; one arm at
  0.25, the other 0.05: 0.325). Band (c): P(in band) about 0.47-0.50 at mean rate 0.10 or 0.90 (splits included),
  >= 0.994 at 0.50 (V, b103 §1.3, b113 §3); the §16 saturation flag is the second guard.
- **[v6.2: N9]** G2(a) tolerates 2 of 8 (25%) per arm while G3 fires above 0.10, so such a pilot funds a study whose
  categorical claims G3 will likely withhold. The GO packet prints each arm's pilot terminal-stop share (custodian, not
  Q); no GO rule changes. **[v6.5: b140-F18]** GO is **mechanical**: GO iff none of G2 (a)-(c) holds and every §21
  receipt is PASS; the owner's signature records that result and adds no judgement. Any abort after GO is reported in
  the paper with its time, reason and the facts seen (§23 exposure field), and is a study cancel under §11 only if it
  meets that rule; otherwise it is a deviation (§23b). **[v6: m14]** Operator sees pooled cost and status only; per-arm
  facts go to the custodian; no Q field in any operator input (logged). **[v6: M5]** A no-go ends this design; a
  redesign is new and prospective (own F0, review, owner decision listing pilot facts seen, new disjoint pilot, never
  pooled). **[v6.5: b140-F16]** No second pilot inside this design (v6.4's second-pilot sentence is deleted).
## 13. Money quantities, containment and reservation
**[v6: B2, m4, C-06, C-08]** Eight quantities, each defined once, all in integer micro-USD:

| Quantity | Definition |
|---|---|
| billed | the provider's charge; reconciliation only |
| booked | the key ring's charge at cache rates (0 for unbilled classes); bookkeeping only, never a cap input |
| B_ue(r) | **[v6.1: RT-1]** uncached-equivalent charge of request r from its reported usage: every input, cache-read and cache-write token at the uncached input rate, output at the output rate, **plus F_r = every per-request, tool or other non-token fee of r at its dated price**, rounded up; classes the key ring books at 0 included in full. Neither billed nor booked. |
| C | per-song allowance in B_ue units (fees included), equal in both arms; stop when B_ue committed + w_ue(next) > C, where **B_ue committed = settled B_ue plus w_ue of every unsettled (held or uncertain) request of the cell** (b98 part 3, relation (c)) **[v6.7: RP-202-P5]** |
| w_ue(r) | pre-dispatch upper bound of B_ue(r): proven input bound, output at max_tokens, plus the maximum fee r can incur, rounded up |
| kappa | **[v6.1: RT-2]** max(1, max over every priced class c the route can trigger of price_c / the rate B_ue applies to c), from the dated published price (§13.1) |
| U | funded per-cell bound = ceil(kappa x C) + rho, rho = one micro-USD per admissible request (144 at N = 3) for rounding; **[v6.1: RT-1]** fees are inside C, so rho has no fee term |
| W | structural maximum (sum of w_ue over every admissible request at maximum size); disclosure only, never reserved |

- **[v6: B2]** Settled = definitive terminal state with reported usage; until then a request sits in H at w_ue. **S_p**
  = sum of B_ue (fees included) over settled requests of pot p (not billed); **H_p** = sum of w_ue over dispatched,
  unsettled requests; **R_p** = unspent reserved capacity of started, not ended blocks, disjoint from S and H, >= 0.
- **[v6: B2]** Invariant at every atomic transition (reserve, dispatch, settle, hold, release), per pot and globally:
  **kappa(S_p + H_p) + R_p <= Cap_p** and the sum over pots **<= 400,000,000 - X** for the operating pots (§13.1).
- **[v6.1: RT-1]** Fees enter S at settlement inside B_ue, so kappa(S + H) + R tracks the whole bill; releasing R_block
  frees only the unspent remainder (paid fees stay in S). Reconciliation checks **billed(r) <= kappa x B_ue(r)** per
  settled request, so a correctly billed fee passes and only a real table error fails. No fee in the dated price list:
  F_r = 0 is recorded with that receipt and a fixture plants a fee to show it is caught.
- **[v6: B2, "block"; v6.1: RT-4]** **One containment level, the block.** Core and extension blocks reserve **20U**
  (10 pairs), the pilot block **16U**, a dev round **2sU_dev (= 16U_dev at s = 8)** (§13.2) **[v6.3: DF; v6.5:
  b141-4]**, the verification block **V** (§13.3) **[v6.5: b140-F3]**. A block starts iff Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the global sum + mU
  stays within the operating cap and the §11 headroom holds. Pairs and cells reserve nothing: dispatch moves kappa x w_ue
  from R_block to H; settlement moves w_ue out of H, B_ue into S, kappa(w_ue - B_ue) back to R_block. The cell stop keeps
  each cell within U, so a started block is **always fundable to completion**; whether it completes depends on §11
  block-level halts (a halted block is truncated, §11, §17). Block end releases R_block; unresolved H stays encumbered.
- **[v6.7: RP-202-P3] (RD)** **Journal lock on process death**: one writer per journal path, holding the lock across
  check, append and flush (steer §9). If the holder is killed, the lock is an OS file lock that ends with its process,
  or a lock file that the driver script treats as stale once the process id recorded in it is no longer alive (checked
  and logged before any takeover). Before the next check, dispatch or block start, the new holder replays the journal
  from its last flushed entry; held requests stay held at w_ue. A journal that cannot be read or replayed consistently
  is a **study-level halt** (§11), with no send.
- **[v6: B2]** "spent" in any start rule := kappa(S + H); capacity released only on definitive termination; no
  negative entry; uncertainty never freed. **[v6: m12]** w_ue uses a proven bound on the exact serialized input with
  the pinned tokenizer (not chars/2). **[v6: m17]** Price and caps re-checked before each block (and each request where
  price can change mid-block); a change invalidating U or kappa is a **study-level halt** (§11) **[v6.5: b140-F1] (RD)**:
  no restart at a new kappa or U inside this design. **[v6.6: b145-A8]** This holds from the F0b-4 price receipt on,
  the V block and the dev phase included (before H2): kappa and the U_k grid are fixed by that receipt, C_dev, D, C,
  n_G and g_max follow by the H1 formulas, and none is ever recomputed at a new price. A price change between H1 and
  the F0b-4 receipt is simply the price the receipt records (no halt). A change after the receipt ends the design with
  money retained; any later attempt is a new prospective design.
- **[v6.1: RT-3; v6.2: N5, ST-3]** Reconciliation cadence and exposure. (i) Per settled request: every reported usage
  field must map to a priced class in the dated table (an unknown field, tier or fee = pricing-table error, stop before
  the next dispatch). (ii) Billed check: provider-reported charges are compared with kappa x B_ue after the first pair
  of every block and at every block end. **No dispatch happens while any billed check is open; a block does not start
  until the previous block's end check has closed PASS.** **[v6.6: b145-A6]** The V block has no pairs: its only billed
  check is its end check, whose L_bill is the value derived from its own 4 probes (dispatched as its first 4 requests)
  and logged before that check closes; the check closes under the completeness rule below like any other. **[v6.5: b140-F2]** (RD) **Completeness**: a billed check
  closes (PASS or FAIL) only when the provider's usage report covers the interval up to t_last + **L_bill**, where t_last
  is the settlement time of the last request of the checked interval and L_bill is the F3 lag (§23a); a check stays open
  while any request of its interval is held (uncertain), so held w_ue never leaves a check. A report that does not cover
  t_last + L_bill cannot close the check. **Billing pause**: a check not closed by t_last + L_bill + T_b (F3) puts the
  study in a pause (no dispatch, no block start, nothing halted, cells not yet dispatched wait); the pause ends when the
  check closes. A pause longer than **T_pause = 168 hours** (7 days) is a **study-level halt** (§11) **[v6.6: b145-A11]**:
  in the pilot, core or extension no later block starts (study ends, analysed as registered); in the dev phase the
  F0b-2/3 receipt is **BLOCKED**, not FAIL: the design stops without a no-go verdict, money retained, and any restart is
  a new design. Every pause is logged with its interval and reported. So at most one block's spend is unchecked: with true/table ratio g on a known class the
  undetected excess is <= (g - 1) x (that class's table-priced spend in the block) <= (g - 1) x 20U (pilot 16U, dev round 2sU_dev, V block V), and X
  absorbs any g <= **g_max = 1 + X / max(20U, 2sU_dev, 16U_pilot, V)** **[v6.4: GM; v6.5: b141-4, b140-F3]** (2sU_dev
  = 16U_dev at s = 8; V = 5,000,000 never dominates at U >= 250,000), stated in the registration with each term (U_pilot = U, §12, so 16U_pilot never dominates; 2sU_dev (s = 8) dominates iff U < 0.8 U_dev, which §14.1 step (1)
  can produce). Values at X 60,000,000 (truncated; recomputed `python -I`, unchanged by V): 3.32 at U = U_dev =
  1,293,103 (r 2, the owner's option d) [v6.3: DF]; at that edge, if §14.1 picks U_k <= 1,034,482 (20U_k < 2sU_dev = 16U_dev at s = 8
  = 20,689,648), g_max = 1 + 60/20.689648 = **3.90** **[v6.6: b145-P4]** (the superseded v6.3 form is in Appendix Z
  **[v6.7: b158-r1]**).
  ST's proof: liability <= 400,000,000 if every table error has g <= g_max and is caught at the next billed check; only a
  verified provider-side limit (§13.1) is unconditional, and its status is stated. **[v6.5: b140-F1]** Because any draw
  on X is a study-level halt (§11), X absorbs at most one error and g_max is never restated on a partly drawn X.
- **[v6.5: b140-F19] (RD)** The 400,000,000 cap counts **provider usage charges before tax** on the study key. Sales tax
  or VAT on those charges, if invoiced, is reported separately and is outside the cap; a non-usage charge (subscription,
  seat, support) is outside the study and never booked to it. The owner may restate this literal before H1 (then tax
  enters kappa as a multiplier (1 + t) from the dated receipt and every edge is recomputed).
### 13.1 Contingency inside the 400 and the provider limit
- **[v6: B2, C-06; v6.1: RT-14; v6.2: N12; v6.3: DF]** Pots: pilot 40,000,000; contingency **X**; dev **D** (§13.2);
  evaluation **E_avail = 400,000,000 - 40,000,000 - X - D**; the verification pot **V** (§13.3) is inside the pilot
  pot and changes no other pot. **[v6.5: OL]** **X = 60,000,000** micro-USD, set 2026-12-10 17:50 EST, before the F0b-4
  price receipt (owner, b136); dev-pot option d (F8, s 8, r 2). **Exposure (owner, restated 2026-12-10 18:03 EST,
  superseding the 17:50 "no")**: yes; facts: lane O 48.68 USD for 80 songs, P1 about 1 USD per song (exploratory, PM
  session 15:58 and 17:43 EST). So **E_avail = 300,000,000 - D**. X is never reserved for ordinary work, pair or block
  completion, or borrowed; it is drawn only for a proven pricing-table error (stop all sends, reconcile, disclose), and
  any draw is a study-level halt (§11) **[v6.5: b140-F1]**. v5 items 2-3 deleted.
- **[v6: B2; v6.1: RT-2]** Before registration every priced class has a dated published price and a kappa ratio: input,
  output, cache read, each cache-write duration, long-context or other size tiers, service/priority/batch tiers,
  regional or residency multipliers, per-request or tool fees (ratio 1, inside B_ue), rounding. A class is **excluded**
  from kappa only with a proof it cannot be triggered: a size tier above the proven serialized-input bound plus 3000
  output tokens; a tier or feature whose request field is absent in the pinned serialized-payload fixture. An excluded
  class that appears anyway fails check (i) above (exposure bounded as in RT-3). F0 fixtures plant a cache-write
  premium, a size-tier premium and a fee and show the invariant and reconciliation hold. **Unbounded price = no-go.**
- **[v6: B2]** Provider-side key limit = defence in depth only, after scope, latency and refusal-vs-429 are verified by
  a dated receipt (U; live calls from V, §13.3); never replaces the local journal. Neither a verified limit nor the
  local bound shown: no-go.
### 13.2 Dev pot D **[v6.3: DF]**
- The §21 item 2 dev rounds are paid calls: s = 8 briefs x 2 arms = 16 cells a round, up to **K = 3** rounds (owner,
  2026-12-10 17:50 EST, b136) **[v6.5: OL, b140-F7]**; dev spend never exceeds **D = 32U_dev (41,379,296 at the edge)**.
  They are paid **inside the 400** from their own pot **D**, never from the
  pilot pot, X or E_avail, and D is booked **before n_G is computed**. **F8**: D = 2 s r U_dev; r = guaranteed rounds
  (**r = 2**, owner option d, 17:50 EST; r <= K); U_dev = U at **C_dev**, the largest grid C_k with U_k <= (360,000,000 - X)/(200 + 2sr).
  D is logged after the F0b-4 price receipt, before the first dev dispatch and G1 receipt; no outcome enters it.
- A **dev round** is a block (2s = 16 cells, m = 2s, reserve 2sU_dev = 16U_dev at s = 8) under §13 and §11; it starts iff D's
  free capacity >= 2sU_dev: rounds 1-2 always fundable; round 3 only if rounds 1-2 together left >= 2sU_dev of D free
  (they spent <= half their worst case) **[v6.6: b145-P4]**. An unfunded or halted round (never rerun, SR) ends the dev phase: F0b-2/3 FAIL
  unless an earlier complete round passed (§21 item 2 pass rule **[v6.5: b140-F5]**); a billing pause past T_pause
  makes it BLOCKED (§13). Unspent D never moves; dev data enter no analysis.
### 13.3 Verification pot V **[v6.5: b140-F3] (RD)**
- The live F0b checks are paid from **V = 5,000,000** micro-USD, booked inside the 40,000,000 pilot pot (never from X,
  D or E_avail) before the first live check, with its own journal under the §13 invariant and one billed check at its
  end (the V block). V is spent before the first dev dispatch; unspent V never moves.
- **[v6.6: b145-A5] (RD)** **V is a sub-pot of the pilot pot**: the V journal's S_V, H_V and R_V are summed into the
  pilot pot's S_p, H_p and R_p in every start test and invariant check of the pilot pot. **Exception to the block-end
  release (§13)**: the V block's end releases nothing; its unspent remainder stays booked to V (**V retained**) until
  the end record of the study. So the pilot pot's free capacity is at most 40,000,000 - 5,000,000 = 35,000,000, and the
  pilot block start test (Cap 40,000,000 - [kappa(S_p + H_p) + R_p] >= 16U, V included) enforces **16U + V <=
  40,000,000** by itself. Fixtures: a pilot block start with 16U one micro-USD above 40,000,000 - V refused; a release
  out of V at the V block end refused; any transfer out of V refused.
- Check list (live requests, each with kappa x w_ue <= 250,000 micro-USD, forced by small inputs and max_tokens):
  L_bill posting-lag probes 4; MG-1101 terminal-request-with-tool-history contract proof 4; provider-limit scope,
  latency and refusal-vs-429 (only if a provider limit is claimed) 6; m13 error classes (malformed or over-limit
  requests, expected zero-cost) 4; spare 2. Total 20 requests x 250,000 = **5,000,000**. Rate-limit headers (§11 pacing
  receipt) and the refusal signal's presence in the response schema are read from these same responses; the refusal
  signal's meaning comes from the pinned documentation (no request is made to provoke a refusal).
- **Recomputed edges**: E_avail, n_G and the floor edge do not change (V is inside the pilot pot): default edge
  **1,293,103** (n_G 100; 90 at 1,293,104), 120-pair edge 1,102,941, D 41,379,296, E_avail 258,620,704 at the edge. The
  pilot condition becomes 16U + V <= 40,000,000 (U <= 2,187,500), not binding below the floor edge. g_max unchanged
  (3.32; 3.90 case unchanged). V's own error term: g <= 1 + X/V = 13.
- **L_bill** (F3, §23a): L_bill = 2 x the largest posting lag observed over the 4 probes (settlement to appearance in the
  usage report), rounded up to the report's bucket width, at least one bucket. No probe visible in the report within
  72 hours = no billed check possible = no-go (F0b-3 FAIL).
## 14. n_G rule
- **[v6: M13; v6.3: DF]** **n_G = min(P, 10 floor(E_avail / (20 U)))**, P = 150 or the sealed short count (§3.1),
  E_avail = 360,000,000 - X - D (micro-USD; no hardcoded 300); financial capacity only (reservable blocks, not completed
  pairs). n_G >= 100 iff E_avail >= 200U; under F8 (s = 8) iff **U_dev <= (360,000,000 - X)/(200 + 16r)**.
- **[v6: m1; v6.3: DF]** n_G at U = U_dev, X = 60,000,000 (truncated; V, `python -I`; r = 0 is v6.2, b102 §1.3, b113 §7):

| U (USD) | r = 0 (D = 0) | r = 1 (D = 16U) | **r = 2 (D = 32U)** | r = 3 (D = 48U) |
|---|---|---|---|---|
| 1.00 / 1.10 / 1.25 | 150 / 130 / 120 | 140 / 120 / 110 | 130 / 120 / **100** (D 40, E_avail 260 USD) | 120 / 110 / 90 |
| 1.50 | 100 | 90 | **80** (D 48, E_avail 252 USD) | 70 |
| floor edge U_dev (micro-USD) | 1,500,000 | 1,388,888 | **1,293,103** | 1,209,677 |
- **Floor check [v6.5: OL, b141-1]**: under the owner's option **d** (r 2, X 60,000,000; 2026-12-10 17:50 EST) the
  floor edge is **U_dev <= 1,293,103** micro-USD (n_G 100; 90 at 1,293,104); **120 pairs need U_dev <= 1,102,941**
  (= floor(300,000,000/272); b132, b126 M1), so 120 is reachable below that U and out of reach at U 1.25; U 1.50 gives 80
  (no-go). If the dated price puts U at the largest grid C above the edge, §14.1 picks a smaller C (more G1 stop risk);
  the dev-pot options not chosen are recorded in Appendix Z only **[v6.6: b145-A4]**. g_max 3.32 at the edge (§13).
- **[v6.6: b149-ST]** **Two 120-pair bounds** (both correct; they bound different things). The 1,102,941 above is the
  bound when the study runs at U = U_dev (D = 32U). Under §14.1 step (1) D stays at its C_dev value while the study runs
  at a smaller U_k, so 120 pairs need **U_k <= floor(E_avail / 240)** with E_avail = 300,000,000 - D. Worked example at
  kappa 1 (`python -I`, exact integers): C_dev 1,250,000, U_dev 1,250,144, D 40,004,608, E_avail 259,995,392, bound
  **1,083,314**, so the largest such grid step is C_k 1,050,000 (U_k 1,050,144, n_G 120).
- **[v6: OF, M10, C-13]** **Owner floor (rulings §93): n_G >= 100, 120 preferred, 2026-12-10 14:58 EST, before any
  pricing. No post-price waiver**: n_G < 100 is no-go (retain the money or a new prospective design); 60-90 withdrawn.
- **[v6.1: RT-15]** The floor is a **funding condition at registration**, not a guarantee of analysed pairs. If a later
  stop (m17, pricing error, §11 halt) truncates the core, it is analysed as registered: planned n_G, realized initiated
  pairs and the §17 bounds are reported; no top-up from X, no replacement briefs.
- **[v6: m2, 82-m2]** Blocks of 10 kept (sealed order, balanced orientation, containment). Unused fundable capacity
  (<= **9** pairs, < 20U; V, b103 §3.3; b113 §10) and pool-limited capacity above P are disclosed, not rounded up;
  a non-block core needs a new prospective rule.
### 14.1 Choosing C **[v6.1: RT-10]** (rule fixed now, outcome-blind; formula F5 in H1)
- Grid C_k = k x 50,000 micro-USD up to the first C_k >= W; U_k from the dated price. **[v6.3: DF]** (0) C_dev, D (F8,
  §13.2) and n_G(k) = min(P, 10 floor(E_avail / (20 U_k))); dev rounds at C_dev must pass (§21 item 2); G1 then runs on
  the final binary. (1) The **largest** C_k <= C_dev with n_G(k) >= 120: G1 (§21 item 1) passes in both arms -> C = C_k.
  (2) Else C_dev, same test. (3) Else no-go. At most two G1 receipts, each logged (C_k, U_k, n_G(k), stops).
- Why largest, not b110's smallest passing C: the largest fundable C minimises terminal stops and the d\* bias (§1) and
  is set by price and floor alone. Inputs: price, W, floor, G1 stop counts, B_ue per path; no Q value, dev outcome or
  pilot fact; inputs logged (m14). **[v6.2: N3; v6.3: DF; v6.5: b140-F4]** All formulas F1-F8 are frozen in H1. The
  **latency- and lag-based values** (F1 deadline, F2 threshold from L99; F3 T_b and L_bill) are logged before the first
  dev dispatch and never changed. The **binary-dependent values** (F4 input cap = sum of the MG-1127 proven per-request
  input bounds at maximum size on the final binary; W; the grid end, first C_k >= W) are computed on the final binary
  after the dev phase and logged with the binary and input-schema hashes **before the first G1 receipt**, then carried
  into H2 (F4's output cap 432,000 is binary-independent and fixed now). During dev the F4 input cap and W are computed
  on the dev binary and logged per round; a shared bug fix that changes them is logged with the new value. No value
  changes after a G1 or pilot result (else new design).
- **[v6.2: N10]** Stated side effects: (i) n_G(k) sits at the band edge, so a small m17 price rise halts the study and
  a truncation falls under the floor more easily (analysis matter, RT-15); (ii) "minimises stops" assumes stops are
  monotone in C (prefix equivalence). No slack block is reserved (H1).
- **[v6: B1, C-14]** F0 does not pass by setting C artificially low: G1 (§21) bounds terminal stops at the chosen C.
- **[v6.6: b149-E]** **Effort enters no money quantity.** U = ceil(kappa x C) + 144 with kappa from the price receipt
  (thinking tokens are billed as output, so no new priced class) and C from the grid; rho, max_tokens 3000, the F4 caps
  and W do not depend on effort. So effort medium (L6) leaves U_dev <= 1,293,103 and n_G 100 unchanged. Effort changes
  realised spend per song, max_tokens truncations (answer defects, §10) and latency (F1, F2). Its risk is a G1 or
  dev-round failure at C_dev, which is a no-go under step (3); lowering max_tokens or the F4 caps is not a remedy (they
  never set U). The owner kept medium with this risk explained (§23, L6).
## 15. Extension
- **Option A** (owner, 2026-12-10 17:50 EST, b136 **[v6.5: OL]**): core n_G is the sole primary. A script that sees no Q value (inputs logged, **[v6: m14]**)
  then starts blocks of 10 pairs in sealed order while §13 admits 20U, up to P pairs: supplementary and pooled
  descriptive, never promoted (B and C not chosen, Appendix Z). Never-started reserve
  briefs are not missing core cells. **[v6.1: RT-4]** A started block is fundable to completion; a halt truncates it.
## 16. Analysis
- Primary: paired difference with Newcombe (1998) method 10 95% interval on the core pairs with **both cells initiated** (the
  **analysed pairs**), estimand d\* (§1). **[v6.1: RT-5]** An **initiated pair** has at least one cell initiated; a
  half-initiated pair (stop between its two cells) has its uninitiated member administrative missing and enters the §17
  worst/best bound tables; counts of complete, half-initiated and uninitiated core pairs are printed beside the primary.
- Report numbers first ("the difference was X (95% CI a to b)"), then the four cells. **[v6: m10; v6.3: CT]** When
  min(f, g) <= 2 (the study's own rule) the exact conditional McNemar (McNemar 1947; Fagerland et al. 2013: conservative) is in
  the same sentence, with the one-sided-discordance caveat: method 10 covered 0.926-0.942 (D 0.10-0.20; 0.881 at n 100,
  D = Delta = 0.02) in **the study's own simulation (b98 part 2 §3)**, not a Newcombe figure.
- **[v6: m7, m8]** Decision-useful difference 0.15-0.20; precision grid row at the funded n_G shown (b98 part 2 §2/§7);
  0.10 is a discussion threshold; **no equivalence test**; an interval containing 0 does not show ineffectiveness.
- **[v6: B1, 82-X1; v6.1: RT-7, RT-8; v6.2: N4, ST-1, ST-2; v6.5: b140-F12]** t_a = (ceiling, deadline and F2
  latency-timeout stops) / (arm a cells of the analysed pairs); F2 timeouts truncate a would-be answer as a ceiling stop
  does, so they are inside the lemma's bound; each class is printed separately. G1 (§21 item 1) runs every path at the
  source p99 latency, below the 2 x L99 threshold, so **G1 does not screen latency**; this is stated; shares over all initiated cells printed alongside. G3 (stricter than steer §8, OS-9, §23a) fires if (i) t_a exceeds **0.10** in either
  arm, or (ii) t_GEN and t_P+ differ by more than **5 percentage points**, or (iii) the provider-side stop shares (same
  denominator) differ by more than **5 percentage points**. If G3 fires, the primary is retained with per-arm counts,
  the workflow caveat is stated and no categorical claim is made. If not: "the realized |d\* - d| <= 0.10 < 0.15, under
  prefix equivalence and D1-D2 (the study's lemma, §1)". The realized bound max(t_GEN, t_P+) is always printed by the interval, with
  per-class counts and, as information only, each t_a's exact one-sided 95% Clopper-Pearson upper limit (realized 0.10
  at 100 pairs allows up to 0.164; 0.157 for 12 of 120) [v6.2a: b120]. G3 stays a point rule on realized shares.
- **[v6.1: RT-18]** **Saturation flag**: both arms' analysed qualified rates < 0.10, or both > 0.90, gives counts and
  interval only ("floor (ceiling) of the endpoint; no comparison possible"). A one-arm floor or ceiling is reported as
  such with the usual interval sentence. No outcome-dependent change of G1-G3 or the flag.
- **[v6: B1, 82-M8; v6.2: N7]** Per arm beside the primary: initiated pairs; ceiling, deadline, W-bound, provider/admin.
  missing, driver-fault, instrument (§7), truncated-block, **N-exhausted attempt, assigned-policy-failure song** counts;
  **[v6.5]** F2 latency-timeout, 429, content-refusal, pacing-wait and billing-pause counts.
- Key secondary: qualified songs per B_ue USD per arm **[v6: B2]**. Mechanism measures descriptive.
- **Limitations**: **L-brief** (§3.1); L-dstar (at-cap estimand); L-review (internal reviewers only); **[v6.2: N7]
  L-N** (tool calls compete with drafts for N: a GEN-heavy route to Q = 0 inside the assigned workflow); **[v6.2: N2]
  L-profile** (G1's profile comes from RC1 requests of other task shapes and max_tokens, and possibly other effort
  values, not F16 windows at effort medium; the extraction log records the effort values found **[v6.6: b149-E]**; a screen).
## 17. Missingness
- Initiated and failed = Q 0 **[v6.5: b140-F15]**. Uninitiated core pairs, uninitiated cells of a truncated block and uninitiated members of
  half-initiated pairs **[v6.1: RT-4, RT-5]** = administrative missing: worst/best bounds (Horowitz and Manski 2000
  **[v6.3: CT]**), intended/attempted/evaluable denominators, method 10 on each bound table **[v6: 82-m3]**; driver-fault
  and provider-stop cells per arm. No missing-at-random claim (Rubin 1976).
## 18. Sensitivities
Newcombe method 8; exact conditional McNemar (McNemar 1947; Fagerland et al. 2013) **[v6.3: CT]**; provider-side stops
(song and block level) as administrative missing with bounds **[v6: M4]** (beside the primary); instrument-excluded **[v6: M3]** (ambiguous Q10/Q11 failures counted as instrument here only, §7 **[v6.8: b164-C4]**); ceiling truncation at 0.75C/0.5C (exact only if
prefix-equivalence mocks pass); extension; missing-pair bounds; **no clustering row** (owner: clustering = no, 2026-12-10
17:50 EST, b136 **[v6: M9; v6.5: OL]**; pairs independent, no family defined); 429 stops as administrative missing with
bounds **[v6.5: b140-F11]**; no ITT rows.
## 19. Listening appendix
Optional, owner-only, after the primary; separately authorised; <= 60 min; randomized, key outside; no participant study.
## 20. Engineering prerequisites
- §9/§13: MG-1079 journal (per-song ceiling, reserve before request, single authority, replay-identical); B_ue counter
  with F_r **[v6.1: RT-1]**, kappa over every class **[v6.1: RT-2]**, block invariant, usage-field and billed checks
  with no dispatch while open **[v6.1: RT-3; v6.2: N5]**, per-request log (committed-before, w_ue, cap hash, ms);
  proven token bound MG-1127 **[v6: m12]**; F1-F4 from the H1 formulas **[v6.2: N3]**; pot D (§13.2), SR (§11) **[v6.3]**;
  **[v6.5]** pot V (§13.3), billed-check completeness with L_bill and billing pause (§13), study-level halts and the
  X-draw block-start refusal (§11), outage counter k = 3, pacing from rate-limit headers, refusal-signal classifier,
  Q sealing until the last end record, arm-blind m13 reconciler (§11).
- Q9-Q11/§7: raw answer and tool-result logs; sidecar, NE5', PB-36, NE6'; classifier **[v6: M3]**. §2-§5/§10:
  brief-only state, critique 0, fresh workspace **[v6: M8]**, harness validation both arms **[v6: M1]**, symmetric
  repairs, backstop = driver fault **[v6.1: RT-6]**, no remaining-time or remaining-C value in any request (D1) and
  in-flight-at-deadline booking (D2) **[v6.2: ST-1]**, MG-1133 census, MG-1135 (MCP wording), MG-1101 (BLOCKED).
  Pilot GO: MG-1141, MG-1142, MG-1129 goldens, MG-1096 recorded pass. G1 profile extraction script and manifest script (§21 item 1) by EL
  **[v7.0: b183-G5]**.
## 21. F0 acceptance
F0a (read-only design) and F0b (implementation and qualification). Exit receipts (glossary map), each PASS, FAIL or
BLOCKED/UNKNOWN with evidence. Research acceptance values:
1. **[v6: M10, OF, B1, C-14; v6.1: RT-8, RT-13]** (F0b-4) Priced bounds give U with **n_G >= 100** at the C chosen by
   §14.1, and **G1**: a synthetic ordinary path = one song through the arm's complete assigned workflow on the exact
   candidate binary, zero-send, mock provider, dev-stream briefs, usage and latency profiles per the rule below;
   "ordinary" excludes planted faults. **n_syn = 40 initiated paths per arm** (same arm-neutral specs in both);
   numerator = terminal non-answer stops (ceiling, including w-bound stops where the answer would have fitted,
   deadline F1, and F2 latency timeouts **[v6.5: b140-F12]**, which the p99 mock paths cannot produce: G1 does not
   screen latency). **PASS iff stops <= 4 of 40 in GEN and <= 4 of 40 in P+**; else that C fails (§14.1). Part of B1
   closure (b103 §1.7 item 5). F1-F3 values are logged before the first dev dispatch and the F4 input cap, W and grid end
   on the final binary before the first G1 receipt (§14.1 **[v6.5: b140-F4]**); G1 follows the dev pass **[v6.3: DF]**.
   **Profile rule [v6.1: RT-13; v6.2: N2]** (H1). Source: a hashed **manifest** of RC1 record files (path + sha256) with
   a cut-off T_cut already past at H1; **[v6.5: b140-F17]** the manifest is **all RC1 request-record files under the
   roots named at lock (⟨LOCK⟩ manifest roots) with mtime < T_cut**, listed by a manifest script whose hash is in H1
   (no hand selection; **[v7.0: b183-G5]** written by EL and committed before H1; RT, not its writer, checks before H1
   that it lists every file under the roots with mtime < T_cut and selects nothing by hand); every request of the study's model id in them, pooled, **no status, lane, arm,
   brief, effort or outcome filter**; only `output_tokens`, `latency_ms` and the request's `effort` setting are read
   **[v6.6: b149-E]**. The extraction script's hash is in H1 before it runs; EL (who wrote no part of v6-v6.2) runs it
   and publishes only n, each of the first two fields' p50/p90/p99 and the count of requests per effort value (absent
   counted as "absent") (M6 exposure log). Output is capped at max_tokens = 3000; a path at a capped value is a truncated answer (answer defect,
   §10). Fallback (output 3000; latency p99 120,000 ms, I) **only if the manifest yields n = 0**. Per arm: output per
   request at source p50 (16 paths), p90 (16), p99 (8); latency at source p99 in every path; input at the proven bound.
   **[v6.2: N11]** In both arms every attempt not accepted by the shared mock schedule (fixed per path) uses all N
   requests (GEN by tool calls and drafts, P+ by drafts and issue turns). **RT PASS iff** run script hash = H1 hash;
   fields read = {output_tokens, latency_ms, effort}; manifest hash and T_cut equal to the log; 0 status, Q, lane or arm
   fields read; extractor not a design author; paths 16/16/8 per arm (data from the F0b-4 stage; criterion fixed now).
   **Roots rule [v7.1: b194-C1]** (H1). The lock-block field "manifest roots" is not chosen by anyone: it is the output
   of this rule. RC1 = the exploratory runs this design uses as design input only (§23). The committed RC1
   request-record path classes, taken from this design's own definitions, are: (a) the key ring's lane (§13,
   "booked"); (b) lane O and (c) lane P1 (§23 X exposure and floor rows); (d) every further exploratory lane run under
   the owner's per-lane key rule (7A, §11), one class per lane. Each class includes its same-cell reruns (attempt 2 and
   later, §11) beside attempt 1. For each class the root is the one directory, on the branch the lane commits its
   records to, that holds the class's committed request-record files; a class with no committed request-record file
   with mtime < T_cut is listed with root "none". Manifest roots = the list of (class, root) pairs in the order
   (a)-(d), nothing added and nothing left out. Outside every class: mock and zero-send runs (no provider request) and
   every request of this study (V, dev, G1, pilot, main), all after H1 and so after T_cut. EL writes this list as the
   **roots record**, naming for each class the lane record that names its directory, and commits it before H1;
   research copies it into the lock block byte for byte and chooses nothing. **RT roots-completeness check** (before
   H1): RT, who wrote neither the roots record nor the manifest script, lists every RC1 lane named in the 7A key
   mapping and in each key's lane log, and checks that each lane has exactly one class and that no committed
   request-record file of any lane with mtime < T_cut lies outside its class's root; RT reads paths and file counts
   only, never record content; PASS or FAIL dated before H1; a FAIL is fixed by EL and checked again before H1.
2. **[v6: M7; v6.1: RT-12; v6.5: b140-F6]** (F0b-2/3) Dev set: **8 dev-stream briefs** written by DW (§3.1) after H1
   under the H1 dev-stream rule; ids and hashes in the **dev-set log**, hashed before the first dev dispatch and carried
   into H2; disjoint from pilot and evaluation streams. **Pass rule [v6.5: b140-F5]**: **PASS iff, in one complete round
   on one binary hash, each arm has Q = 1 through the independent oracle on >= 2 of 8 dev briefs**, every Q = 0 in that
   round carries a §11 class, no instrument failure, and the oracle fails closed on every planted negative. Arms never
   pass in different rounds; a halted or incomplete round never passes, whatever its first cells show. One shared template for both arms; after it only **adapter bug fixes** (a defect
   reproduced on a planted or logged fixture), applied to both arms wherever code or text is shared; prompt-wording
   **tuning** banned in both. Each round runs the whole dev set in both arms; stop at the first passing round or after
   **K = 3** rounds (owner, 17:50 EST **[v6.5: OL]**), same K for both. **[v6.2: N8]** K reached, or dev funding
   exhausted (§13.2 **[v6.3: DF]**), without a passing round = F0b-2/3 FAIL = no-go for this design (a billing pause past
   T_pause = BLOCKED, §13). Every
   change logs dev brief id, prompt/schema/handler hash, bug fixture, arm(s) touched and arm-only vs shared; per-arm fix
   counts are reported in the paper. No arm is tuned toward a favourable Q; a pass is a pipeline check, not a target.
3. **[v6: B2; v6.1: RT-1, RT-2, RT-3]** (F0b-3/4) B2 zero-send fixtures pass: premium on every request, planted size
   tier and fee, concurrent/restart, partial and uncertain dispatch, rounding at the boundary and one micro over, cap
   refusal, block start one micro short refused, planted price rise stops, unknown usage field stops; **[v6.2: N5,
   ST-3]** dispatch while a billed check is open refused, block start before the previous end check closes PASS refused,
   a check open past t_last + L_bill + T_b starts a billing pause (no dispatch, no halt) and a pause past T_pause is a
   study-level halt **[v6.6: b145-A3]**; **[v6.2: ST-1]** grep of every serialized request and harness rule for elapsed
   or remaining time or remaining C/token allowance = 0 (D1), planted in-flight-at-deadline request booked as deadline
   (D2); ST's written proof (numbered lemmas, §25) of the conditional bound of §13; v6.3 fixtures in §25 Money, Guards.
   **[v6.5]** Added fixtures: a block start after an X draw refused (F1); an m17 rise halts the study, no later block
   (F1); a late charge keeps the billed check open, a report not covering t_last + L_bill cannot close PASS, a held
   request keeps its check open, a pause past T_pause is a study-level halt (F2); V journal: transfer out of V refused, V cap one micro
   over refused (F3); content-refusal signal vs refusal-like text (F10); 429 booked song-level provider-side, pacing
   waits without a send (F11); F2 timeout counted in t_a (F12); outage counter at k = 3 (F9); onset boundary - 1 tick
   and velocity-1 (F14); reconciler input has no arm or Q field (F15); dev pass rule: arms passing in different rounds
   = not PASS, halted round = not PASS (F5). **[v6.6]** Added fixtures: pilot block start with 16U one micro-USD above
   40,000,000 - V refused and V block end releases nothing (A5); V block end check closes only with its own L_bill
   logged (A6); pacing evaluation at C_dev and before H2 (A7); a price change after the F0b-4 receipt and before H2
   halts the study (A8); outage restart refused before 24 h or with an open feed incident, study-level halt at 168 h
   (A9); status-feed branch decided by script, void without a feed (A10); every serialized request of both arms carries
   effort medium and the same thinking field, byte-equal across arms apart from the §9 row 2 differences (b149-E).
   **[v6.7: RP-202-F]** Added fixtures for the four steer §9 B2 classes not covered above, each ending in a halt with
   no send: disk full at journal append; corrupt journal at replay; child process killed while holding the journal lock
   (stale lock taken over only after replay, §13); counter overflow in any money or request counter. Plus a cell-stop
   fixture where held w_ue alone makes B_ue committed + w_ue(next) exceed C (RP-202-P5).
4. (F0a-1, F0b-1) GEN census and Q9 tool screen pass; Q9 thresholds frozen in H2 on synthetic calibration only.
5. (F0b-5, I) MG-1101 conformance proven or the item stays BLOCKED (no pilot). Its live calls, the L_bill probes, the
   pacing receipt and the refusal-signal documentation receipt are paid from V (§13.3) **[v6.5: b140-F3]**. The same
   documentation receipt confirms, for the pinned model id, the effort parameter and value medium, the adaptive
   thinking mode, and names the machine-readable status feed or records that none exists; effort or thinking not
   confirmed = no-go **[v6.6: b149-E, b145-A10]**.
6. **[v6.2: N1]** (F0a-2) Brief-writer rule (§3.1) and H1 hashed before any brief (evaluation or dev) is written; H2
   before seal and pilot.
F0 PASS means "eligible to request a pilot", never authorisation. **[v6: B1]** B1, B2 block F0 exit, registration, pilot.
## 22. Independent review
- **[v6.6: b145-A1]** **ST** in §22 and §25 is the **statistics reviewer of L2** (§23): a fresh independent Claude review
  session with no access to the design's writers (the sessions that wrote ST notes b113 and b126 count as writers), its
  session id a ⟨LOCK⟩ field. **[v7.0: b183-G2]** The PM starts the ST session (as it starts the custodian, §23 L3)
  after the OS-5..OS-9 owner words and before H1, with a start message holding only the design path at the last
  pre-lock commit, the section list below and the b103 and b113 comparison file paths; the PM logs that message's
  sha256 in ST's access log and adds no design text of its own. ST's comments reach research only as a file passed by
  the PM; no design writer contacts ST. ST re-derives method 10/8, McNemar, coverage and d\* **[v6: B1]** with own code and compares with b103 `dstar_r12.py` and b113 `st_check.py`.
- **[v6.7: b158-S4]** **Statistics review before the freeze** (accepted v4 proposal, b87 v4 §1.2, b87:85-87): before H1,
  ST reads this design's counterparts of v4 sections 3-7 (resources and money: §9, §13, §14, §14.1; sampling and units:
  §3, §3.1; variables and endpoint: §4-§8; analysis: §16-§18; pre-pilot and pilot: §12, §21) and writes comments; research
  writes a disposition for each comment. Comments and dispositions are committed in the H1 commit as one file whose
  sha256 is the lock-block field "statistics review file hash" (§23a). A disposition that changes design text makes a new
  draft before H1. v4's Annexes F (result field map, operator fields) and G (guard source, overlap outputs) are
  engineering artefacts that do not exist at H1: ST reads them before H2 and its comments and dispositions are committed
  with H2 (OS-7, §23a) **[v6.8: b164-A1]**.
  Q9R blind to arm outcomes; oracle-independence review of NE5' and the Q1-Q8 parser; reviewer and custodian inputs
  logged **[v6: m14]**. Research and PM give separate verdicts; the owner signs. Red teams are not peer review.
## 23. Owner choices
**[v6: M6; v6.2: N1; v6.5: OL, b140-F7, F8]** Order: principles and every H1 owner value before the writer's first
input (X also before the F0b-4 price receipt); built-route values by H1 formulas after F0, before the seal (H2); never
from realized differences. Each row logs time, RC1/process/price facts known, who had access, direction exposure. RC1 is
design input only. All rows below except the legacy rows were answered by the owner in the PM session at 2026-12-10
17:50 EST to packet b132 (b136); the X exposure line was restated at 18:03 EST; the legacy rows L2, L3 and L6 were
answered at 18:19 EST (b136, "Added 2026-12-10 18:19 EST") and L6 was confirmed at 18:23 EST ("Keep medium")
**[v6.6: b145-A1]**; the owner accepted the research readings OS-1..OS-4 at 18:40 EST (b136, "Added 2026-12-10
18:40 EST") **[v6.7: b158-OS]**. The owner accepted OS-5..OS-9 at 18:49 EST (b136, "Added 2026-12-10 18:49 EST"); those
lines fill lock-block fields, not cells of the table below, and that block's T1-T6 line is outside this design **[v6.8:
b164-B1]**. Each owner cell of the table below is a whole b136 line copied byte for byte; research
annotations stand only in the Note column **[v6.7: b158-N1]**.

**Exposure field (all rows answered at 17:50; b140-F7) (RD)**: owner statement for X (restated 18:03, governs): "yes;
facts: O 48.68 USD for 80 songs, P1 about 1 USD per song (exploratory, PM session 15:58 and 17:43)". For every other
17:50 row the owner gave no separate statement; research fills the field from the same moment: *facts known = the X
facts above (lane O 15:58, P1 17:43, both after the 14:58 floor), the b132 packet text and the key totals; who had
access = owner and PM session; direction exposure = none stated (these are pooled exploratory costs, not per-arm
results)*. The same fill applies to the 18:19 rows L2, L3 and L6, the 18:23 L6 confirmation and the 18:40 OS row, for which the
owner also gave no separate exposure statement; at 18:23 the facts known also include b149's explanation that effort
medium keeps 100 pairs but raises the G1 and dev no-go risk. The owner may restate any row's field before H1. Floor
row: its own literal (below).

**Research's disclosed-context note (b140-F8)**: the exposure literals are the owner's statements, recorded verbatim.
Research's context note (b136 "Research's exposure note") stands beside them in the registration and the paper: the
packet text naming this run's cost assumptions, lane O's 48.68 USD for 80 songs (~15:58 EST), P1's ~1 USD per song
(~17:43 EST) and the key totals were in front of the owner. The owner's 18:03 restatement ("yes; facts: ...") now
agrees with the note for X; the paper does not call X or the dev-pot option price-blind. These are RC1 exploratory
process costs, not the study's price receipt (F0b-4) and not a study outcome. The owner may restate any exposure
literal before H1; after H1 only a disclosed addendum.

| Choice | Owner literal (byte-equal to one b136 line; L6 confirmation per §25 Timing) | Note (research, not part of the literal) |
|---|---|---|
| V3-1 margin | none (research row) | Note: 0.10 discussion threshold only; decision-useful 0.15-0.20 **[v6: m8]** |
| V3-2 treatment | V3-2 = GEN, conditional on F0a-1/F0b census; confirmed 2026-12-10 17:50 EST | Note: GEN set of §5 |
| V3-3 ceiling stops | none (research row) | Note: **[v6.1: RT-7, RT-8; v6.2: N4; v6.5: b140-F12]** G3 numbers (§16), realized, t_a incl. F2 timeouts, conditional on D1-D2 |
| V4-1 pilot band | none (research row) | Note: **[v6.1: RT-9]** 2..14 of 16 pooled, plus 3+ of 8 terminal stops and instrument no-go |
| V4-2 N | N = 3 (both arms); confirmed 2026-12-10 17:50 EST | Note: §10 |
| V4-3 Q11 | none (research row) | Note: uniform A; B iff the Q11 F0 exit receipt is not PASS (rule in H1) **[v6.2: N1]** |
| V4-4 floor | Floor 2026-12-10 14:58 EST; RC1 cost exposure: no; facts: none; stated 2026-12-10 17:50 EST | Note: **[v6: OF; v6.1: RT-21]** n_G >= 100, 120 preferred, owner 2026-12-10 14:58 EST, no post-price waiver (§14); the O and P1 figures came after 14:58; research makes no claim about earlier context (b136) |
| Extension | Extension = option A (descriptive, never promoted); confirmed 2026-12-10 17:50 EST | Note: §15 |
| Retry | Retry = none, pilot and main; spend or key refusal = stop, no key-switch rerun; confirmed 2026-12-10 17:50 EST | Note: **[v6.3: SR]** §11; one study key (§11 F20, RD) |
| Content refusal | Content refusal = assigned-policy failure, Q = 0, no repair; recorded 2026-12-10 17:50 EST | Note: signal definition §10 (RD) |
| K | K = 3 (both arms); recorded 2026-12-10 17:50 EST | Note: §13.2, §21 item 2 |
| Clustering | Clustering = no; recorded 2026-12-10 17:50 EST | Note: §18 |
| Onset rule | Onset rule = yes (§4: each aligned 8-bar span 1-8, 9-16, 17-24, 25-32 has >= 1 note-on, velocity > 0; held notes do not count); recorded 2026-12-10 17:50 EST | Note: §4 definition; part of Q5; SysEx excluded (research, R7) |
| Q9 fallback | none (research row) | Note: 9c descriptive with 9a/9b hard; automatic iff no Q9R PASS on Q9-1..Q9-3 before H2 (q9-rule-v3 §12) **[v6: M2; v6.8: b164-C1; v6.9: b169-C1]** |
| Contingency X | X = 60000000 micro-USD; set 2026-12-10 17:50 EST; before F0b-4 price receipt: yes | Note: §13.1 |
| Dev pot | Dev pot = F8, s = 8, r = 2 (option d); recorded 2026-12-10 17:50 EST | Note: §13.2, §23a F8 |
| X exposure | X exposure: yes; facts: O 48.68 USD for 80 songs, P1 about 1 USD per song (exploratory, PM session 15:58 and 17:43); restated 2026-12-10 18:03 EST | Note: governs; the 17:50 "no" is superseded and kept in b136 and Appendix Z |
| Tax basis | none (research row) | Note: 400,000,000 = provider usage charges before tax (RD, §13 b140-F19); owner may restate before H1 |
| Legacy choices (B4o) | none (research row) | Note: inlined below; L2, L3 and L6 answered 18:19 EST, L6 confirmed 18:23 EST **[v6.6: b145-A1]** |
| L2 label and statistics reviewer | L2 = "Accept as proposed (Rec.)": label Exploratory; statistics reviewer = a fresh independent Claude review session with no access to the design's writers, named before the freeze; its hash published before the first paid pilot send; recorded 2026-12-10 18:19 EST | Note: "the freeze" and "its hash" read per OS-1 and OS-2 (row below) |
| L3 custodian and salt | L3 = "Accept as proposed (Rec.)": custodian = a fresh PM-started session, owner fallback; PM holds the salt; recorded 2026-12-10 18:19 EST | Note: owner fallback logged per OS-4 (row below); custodian session id OS-5 (§23a) |
| L6 model and effort | L6 = "Newest Opus, effort medium": exact model id pinned at the freeze; effort medium; recorded 2026-12-10 18:19 EST | Note: "the freeze" = H1 (OS-1); confirmation row below; F0b-5 no-go OS-6 (§23a) |
| L6 confirmation | "Keep medium"; confirmed 2026-12-10 18:23 EST | Note: b149 had explained that medium keeps n_G 100 but raises the G1 and dev no-go risk |
| OS-1..OS-4 | OS-1..OS-4 = "Accept all four (Rec.)": (1) "The freeze" means the moment the design is locked (H1). (2) Both fingerprints (H1 and H2) are published before the first paid pilot send; publishing itself still needs your separate approval. (3) The independent statistics reviewer must not be any session that wrote earlier statistics notes. (4) If custody of the seal ever falls back to you, that's logged as a deviation entry.; recorded 2026-12-10 18:40 EST | Note: research-added readings the owner accepted at 18:40 EST (§23a owner-sight table) |

**Legacy owner choices (inlined from v4 §13, `agents-1210b/b87-study400-design-v4.md:1016-1024`; status per v6.5)**
**[v6.5: b141 "not placed"]**:
- **L1** (b87:1016, arms): v4 "two arms, T vs the strong comparator P+; P vs P+ only as a 0 USD Qwen side table".
  Arms are now **GEN vs P+** (V3-2, owner 17:50). The 0 USD Qwen side table is not part of this design: outside the
  400, H1, the analysis and the paper's primary (RD; the owner may restore it as a separately labelled side table).
- **"The freeze"** in the L2 and L6 literals means the **H1 lock** (the earlier of the two possible readings, H1 or
  H2) **[v6.6: b145-A1]**; owner-accepted as OS-1 at 18:40 EST **[v6.7: b158-OS]**. Everywhere in this design "the
  freeze" is the H1 lock commit (§26) **[v6.7: b158-N4]**.
- **L2** (b87:1017; v4 §1.2, b87:79-87; owner 18:19 EST, accepted as proposed): label **Exploratory** (estimates with
  95% intervals; no p value, alpha or verdict words in the abstract). **Statistics reviewer** = a fresh independent
  Claude review session with no access to the design's writers (not the research lead, engineering, the custodian or
  any session that wrote design text, ST notes b113 and b126 included: OS-3, owner-accepted 18:40 EST); its session id is the ⟨LOCK⟩ field
  "statistics reviewer session id", so it is named before H1; it is ST in §22 and §25. **"Its hash"** is read as the
  frozen protocol's sha256 (the v4 proposal accepted), and both readings of the protocol are covered: **the H1 hash and
  the H2 hash** are posted on a public timestamped registry before the first paid pilot send (text may stay embargoed;
  OS-2, owner-accepted 18:40 EST);
  the H1 bytes include the reviewer's session id. The act of publication still needs its own approval (B6o); without
  it no pilot send happens. ST also reviews the design before H1 (§22, OS-7, §23a).
- **L3** (b87:1018; v4 §4.3, b87:436-451; owner 18:19 EST, accepted as proposed): **custodian** = a fresh PM-started
  session for this job only, its session id the ⟨LOCK⟩ field "custodian session id" (OS-5, §23a); **owner fallback**:
  if that session cannot act, the owner acts as custodian, logged as a deviation entry with the facts seen (OS-4,
  owner-accepted 18:40 EST). **Salt holder** = the PM, who publishes the salt commitment (H2 record, §3 **[v6.7:
  b158-N4]**). The v4 pool of 215 is replaced by §3.1's 178 (owner
  13:3x).
- **L6** (b87:1019; owner 18:19 EST "Newest Opus, effort medium"; owner "Keep medium", 2026-12-10 18:23 EST, with the
  G1/dev no-go risk explained, b149 **[v6.7: b158-N1]**): model = the newest Opus model, exact id pinned at H1 as the ⟨LOCK⟩ field "model id" (the newest
  Opus id in the provider's published models overview at the H1 time, page hash logged beside it; **[v7.0: b183-G6]**
  EL reads the page, saves it and logs its sha256 and the EST read time; RT and PM, neither of them the reader, check
  the id against the saved page, §25 Timing); **effort medium**,
  set explicitly in both arms, adaptive thinking in both arms (§9 row 1); same in both arms; the F0b-5 no-go when
  effort or thinking is not confirmed is OS-6 (§23a). The earlier b47
  recommendation (low) was not chosen. Effort enters no money quantity (§14.1).
- **L7** (b87:1020): superseded by the v6 GEN set and fixed fact block (§2, §5, §9 row 3); contrast label "GEN has
  additional song information on request" (§1).
- **L8** (b87:1021): listening appendix optional, owner-only (§19); separately authorised.
- **L9** (b87:1022): replaced by §11 (retry none, owner 17:50).
- **L10** (b87:1023): "seal the amendment now, money later" is replaced by the H1/H2 order (§23a, §23b); registration,
  cap and keys are separate later approvals (B6o).
- **L11** (b87:1024): replaced by a new dated 400 USD cap and one study key under the per-lane rule (7A, §93; §11 F20);
  the cap's date is set at the owner's B6o approval.
### 23a. Decision table: two hashes **[v6: M9, 82-X1, C-11; v6.1: RT-11; v6.2: N1; v6.5: b140-F7, b141-5]**
**H1 byte rule [v6.6: b145-A2]**. Path, spelled the same in every log and in the registration:
`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` (repository-relative, forward slashes).
Bytes: the **git blob** of that path at the H1 commit as stored in the repository, read with
`git cat-file blob <commit>:<path>` (LF line ends, UTF-8, no checkout conversion, no textconv); never the working-tree
file. The blob must contain no CR byte (0x0D) and exactly one line equal to `## Appendix Z (not hashed)`; else H1 is
refused. The hashed bytes run **from byte 0 up to and excluding the first byte of that line**; they therefore end with
the LF that closes the blank line before it (final-newline rule: nothing is added, removed or normalised; the blank
line and its LF are inside the hash). **H1** = the lowercase hex sha256 of those bytes, logged as exactly one line:
`H1 = sha256(git cat-file blob <commit>:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md, bytes [0, start of line "## Appendix Z (not hashed)")) = <64 lowercase hex>`.
The only difference between the last pre-lock commit and the H1 blob above Appendix Z is the values filled into the
lock-block fields below.
**H1 committer [v7.0: b183-G4]** = research (the design's writer). Research makes the last pre-lock commit and the H1
commit, fills each lock-block value from its named source (EL's roots record under the §21 item 1 roots rule for the
roots **[v7.1: b194-C1]**; G1 row and §21 item 1 for T_cut and script hashes; §3.1 for the grammar hash and the PM's dev seed commitment; EL's read for the model id and page; the session
logs for the two session ids; the H1 commit's git blobs for the statistics review file and the six rule files; the
owner-words record for OS-5..OS-9 and its own path and commit) and writes the H1 log line. RT recomputes the hash and
checks every value against its source; PM checks every value it did not make (§25 Guards b145-A2, §25 Timing).
**Field placeholders outside the lock block [v6.7: b158-N3; v6.8: b164-A2]**: every lock-field placeholder outside the
lock block in the hashed bytes (in prose and in cells) names the lock-block value of the same field; it is never filled
in place and counts as a literal for "0 cells without a literal". The one use that names no field, the §26 glossary
entry defining the placeholder, is exempt by name (§25 Guards). **The freeze** = the H1 lock commit **[v6.7: b158-N4]**.
Hashed **before the F0b-4 price receipt** (RD, b141-5) and before the first input of the evaluation writer and of DW.
Every cell a literal (number, yes/no, named rule, or formula F-n with named inputs); a cell without a literal blocks
H1. **H2**, hashed before seal and pilot: each value = an H1 formula or rule on named F0b receipts, listed with formula
id, input receipt hashes and result. Vague frequency and status words (the list in the §25 preamble **[v6.7: b158-r2]**)
are not used; §25 checks
"0 cells without a literal" per hash at its own time.

**Lock block** (the lock fields; at the H1 commit each placeholder below is replaced by its value and nothing else in
the hashed bytes changes; the six rule-file fields hold the sha256 of the git blob of each §6 file at the H1 commit
**[v6.8: b164-B2]**) **[v6.6: b145-A1, b145-A2]**:
```
manifest roots: ⟨LOCK⟩
T_cut: ⟨LOCK⟩
manifest-script hash: ⟨LOCK⟩
extraction-script hash: ⟨LOCK⟩
grammar hash: ⟨LOCK⟩
dev seed commitment hash: ⟨LOCK⟩
model id: ⟨LOCK⟩ (models-overview page hash and EST time: ⟨LOCK⟩)
statistics reviewer session id: ⟨LOCK⟩
statistics review file hash: ⟨LOCK⟩
custodian session id: ⟨LOCK⟩
q9-rule hash: ⟨LOCK⟩
q9-cases hash: ⟨LOCK⟩
q10-rule hash: ⟨LOCK⟩
q10-cases hash: ⟨LOCK⟩
q11-rule hash: ⟨LOCK⟩
q11-cases hash: ⟨LOCK⟩
OS-5 owner words: ⟨LOCK⟩
OS-6 owner words: ⟨LOCK⟩
OS-7 owner words: ⟨LOCK⟩
OS-8 owner words: ⟨LOCK⟩
OS-9 owner words: ⟨LOCK⟩
owner-words record (path and commit): ⟨LOCK⟩
H1 timestamp (EST): ⟨LOCK⟩
```

**Owner sight of research-added obligations [v6.7: b158-OS]** (b158 S1-S6; RP-190 DN-1, DN-2). Research's readings of the owner's words
that add an obligation the owner did not state are listed here. OS-1..OS-4 carry the owner's 18:40 EST acceptance (§23,
row OS-1..OS-4, a b136 line). OS-5..OS-9 are research-added; the owner accepted each at 18:49 EST (b136, block "Added
2026-12-10 18:49 EST", one line per item) **[v6.8: b164-B1]**. **H1 is not locked until the owner's words on each of
OS-5, OS-6, OS-7, OS-8 and OS-9 are recorded** in the lock-block fields "OS-5 owner words" to "OS-9 owner words", each
a whole line copied byte for byte from the owner-words record named in the lock block (b136 or a later dated addendum),
string-checked like the §23 cells (§25 Timing); the line in field "OS-n owner words" begins `OS-n =` for its own n
**[v6.8: b164-A3]**. If the owner's words change or
decline an item, a new draft carries the owner's version before H1, and the field records those words.

| OS | Obligation (research reading) | Source | Owner sight |
|---|---|---|---|
| OS-1 | "The freeze" in L2 and L6 = the H1 lock: reviewer session and model id fixed before the F0b-4 price receipt | S1 | owner, 18:40 EST (§23 row OS-1..OS-4) |
| OS-2 | "Its hash" = both the H1 and H2 hashes, published before the first paid pilot send; publication approved separately; without it no pilot send | S2 | owner, 18:40 EST (§23 row OS-1..OS-4) |
| OS-3 | Statistics reviewer excludes the sessions that wrote ST notes b113 and b126 | S3 | owner, 18:40 EST (§23 row OS-1..OS-4) |
| OS-4 | Owner fallback as custodian is logged as a deviation entry with the facts seen | S5 | owner, 18:40 EST (§23 row OS-1..OS-4) |
| OS-5 | Custodian session started before H1, its session id in the lock block | S5 | research-added, owner 18:49 EST (b136): lock-block field "OS-5 owner words" |
| OS-6 | L6 made operational: model id read from the models overview with page hash; effort medium explicit and adaptive thinking in both arms; F0b-5 receipt not confirming effort or thinking = no-go (§21 item 5) | S6 | research-added, owner 18:49 EST (b136): lock-block field "OS-6 owner words" |
| OS-7 | Statistics review before the freeze (accepted v4 proposal, b87:85-87, restored, §22): ST reads the design before H1, comments and dispositions committed in the H1 commit (lock-block "statistics review file hash"); Annexes F and G read before H2 (they do not exist at H1) | S4 | research-added, owner 18:49 EST (b136): lock-block field "OS-7 owner words" |
| OS-8 | G2(a) kept as "3 or more of 8 terminal non-answer stops (ceiling, deadline, F2 timeout) in either arm" (§12); it differs from owner-approved steer.md §8 (844e3741f line 245: >= 2 of 8 ceiling stops in either arm). Reason (RT-9): at p 0.10 the 2+ rule ends 34% of designs, 3+ ends 7.5% | RP-190 DN-1 | research-added, differs from steer §8, owner 18:49 EST (b136): lock-block field "OS-8 owner words" |
| OS-9 | G3 kept at t_a > 0.10 in either arm, a t gap > 5 percentage points and a provider-side gap > 5 percentage points (§16); stricter than steer.md §8 (844e3741f line 250: above 20% cap stops or a gap over 10 points); steer's values are the minimums | RP-190 DN-2 | research-added, stricter than steer §8, owner 18:49 EST (b136): lock-block field "OS-9 owner words" |

| Item | H1 cell (literal) | Fixed by / when |
|---|---|---|
| G1 | n_syn 40 per arm; <= 4/40 terminal non-answer stops (ceiling, deadline, F2 timeout) in each arm; profile rule §21 item 1 incl. manifest roots, T_cut, manifest-script and extraction-script hashes ⟨LOCK⟩, fields {output_tokens, latency_ms, effort} (effort counted per value, never a filter), fallback only at n = 0; G1 does not screen latency | research |
| G2 | 3+ of 8 terminal non-answer stops (ceiling, deadline, F2 timeout) in either arm (OS-8); any instrument failure; pooled outside 2..14/16; GO mechanical | research; OS-8 owner words ⟨LOCK⟩ |
| G3 | t_a = (ceiling + deadline + F2 timeout stops) / arm cells of analysed pairs; t_a > 0.10 in either arm; t gap > 5 percentage points; provider-side gap (transport, 5xx, 429) > 5 percentage points (OS-9) | research; OS-9 owner words ⟨LOCK⟩ |
| Saturation flag | both arms < 0.10 or both > 0.90 | research |
| F1 deadline | D_song = 16 x 3N x (2 x L99 + 5,000) ms = 144 x (2 x L99 + 5,000) ms, L99 = source latency p99 (ms), 120,000 if n = 0 (I); pacing waits count | value before first dev dispatch |
| F2 latency threshold | per request 2 x L99 ms; over it after send = F2 latency timeout (terminal non-answer, §11) | value before first dev dispatch |
| F3 billing | L_bill = 2 x max posting lag over the 4 V probes, rounded up to the report bucket, >= 1 bucket (no probe in 72 h = no-go); a check closes only on a report covering t_last + L_bill with no held request; T_b = 24 h after t_last + L_bill, then billing pause; T_pause = 168 h, then study-level halt (dev: BLOCKED) | value before first dev dispatch |
| F4 token caps | output 16 x 3N x 3000 = 432,000; input = sum of MG-1127 proven per-request input bounds at maximum size on the final binary; trip = driver fault | output now; input value on the final binary before first G1 receipt (H2) |
| F5 C rule | §14.1 grid (50,000 micro-USD steps up to the first C_k >= W, W on the final binary), largest C <= C_dev with n_G >= 120 then C_dev with n_G >= 100, G1 pass; at most 2 G1 receipts; no slack block | research |
| F6 money | kappa, U = ceil(kappa x C) + 144, E_avail = 400,000,000 - 40,000,000 - X - D = 300,000,000 - D, n_G = min(P, 10 floor(E_avail / (20U))); g_max = 1 + X/max(20U, 2sU_dev, 16U_pilot, V) with each term (2sU_dev = 16U_dev at s = 8; U_pilot = U); cap = usage before tax; any X draw or m17 invalidation (from the F0b-4 receipt on, before H2 included) = study-level halt; effort enters none of these | research |
| F7 Q9 thresholds | §8 synthetic calibration rule (q9-rule-v3 §10); which may move, which way; Q9 branch: primary iff Q9R PASS on Q9-1..Q9-3 before H2, else the automatic fallback (§8) | research |
| Q9-Q11 rule files | q9-rule-v3, q9-cases-v3, q10-rule-v2, q10-cases-v2, q11-rule-v2, q11-cases-v2 (§6); sha256 of each = the lock-block fields "q9-rule hash" to "q11-cases hash"; they decide Q9-Q11; a change after H1 is a new design **[v6.9: b169-C1]** | research |
| F8 dev pot | D = 2 s r U_dev, s = 8, r = 2, K = 3; U_dev = U at C_dev, the largest C_k with U_k <= (360,000,000 - X)/(200 + 2sr) = floor(300,000,000/232) = 1,293,103 | owner option d 17:50 |
| V pot | V = 5,000,000, a sub-pot of the pilot pot summed into its S, H and R; V retained (its block end releases nothing), so 16U + V <= 40,000,000 is enforced by the pilot start test; 20 live requests, each kappa x w_ue <= 250,000; check list §13.3; L_bill probes first; its end check uses its own L_bill; spent before first dev dispatch | research (RD) |
| Q11 variant | A; B iff Q11 F0 exit receipt not PASS | research |
| N | 3 (both arms) | owner 17:50 |
| Dev stream, pass rule | dev-stream rule: 8 briefs, writer DW (§3.1), grammar hash and dev seed commitment hash ⟨LOCK⟩; ids and hashes in the dev-set log before the first dev dispatch (H2); PASS iff one complete round on one binary hash has Q = 1 on >= 2/8 in each arm; halted/incomplete rounds never pass; bug fixes only; K = 3 reached or D exhausted = FAIL; paid from D | research; K owner 17:50 |
| Retry | none (pilot and main); spend or key refusal = stop, no key-switch rerun; one study key, no block until the owner raises its limit | owner 17:50; one key RD |
| Content refusal | assigned-policy failure, Q = 0, no repair; signal = pinned API refusal stop_reason only | owner 17:50; signal RD |
| 429 | song-level provider-side, Q = 0 if initiated, no resend; pre-dispatch pacing from rate-limit headers; F0b pacing receipt at C_dev before the first dev dispatch and re-evaluated before H2, else no-go | research (RD) |
| Outage, cancel, Q seal | outage = status-feed incident covering the dispatch (script-read; void without a machine-readable feed), or k = 3 consecutive transport/5xx sends (script); restart only after >= 24 h, no open feed incident and the §13 start and headroom rules, else study-level halt at 168 h; cancel only for a non-outcome reason by a person who has seen no Q value and no per-arm count of any kind, logged; Q sealed until the last end record | research (RD) |
| Iteration cap K | 3 (both arms) | owner 17:50 |
| Clustering | no | owner 17:50 |
| Onset rule | yes; part of Q5; raw ticks; PPQ = SMF division; F16 table row; harness reports it in both arms | owner 17:50; details research |
| X | 60,000,000 micro-USD; set 17:50 before F0b-4; exposure yes (O 48.68 USD/80 songs, P1 ~1 USD/song), restated 18:03 | owner |
| Reserve size | 20 briefs (pool 178); exhaustion rule §3.1 | research |
| Floor | n_G >= 100, 120 preferred (OF); exposure no, none (stated 17:50) | owner |
| Extension | A | owner 17:50 |
| Tax basis | usage before tax | research (RD) |
| Legacy L2 | label Exploratory; statistics reviewer = fresh independent Claude review session, no access to the design's writers, session id ⟨LOCK⟩ (named before H1), ST note writers b113 and b126 excluded (OS-3); pre-H1 review of the design, file hash ⟨LOCK⟩, Annexes F and G before H2 (OS-7); H1 and H2 hashes published before the first paid pilot send (publication approved separately; without it no pilot send) (OS-2) | owner 18:19; OS-2, OS-3 owner 18:40; OS-7 owner words ⟨LOCK⟩ |
| Legacy L3 | custodian = fresh PM-started session, session id ⟨LOCK⟩ (OS-5), owner fallback (deviation entry, OS-4); salt held by the PM, commitment in the H2 record | owner 18:19; OS-4 owner 18:40; OS-5 owner words ⟨LOCK⟩ |
| Legacy L6 | model = newest Opus, exact id ⟨LOCK⟩ at H1; effort medium, explicit in both arms; adaptive thinking in both arms; F0b-5 documentation receipt confirms or no-go (OS-6) | owner 18:19, "Keep medium" 18:23; OS-6 owner words ⟨LOCK⟩ |
| Owner sight OS-1..OS-9 | OS-1..OS-4 accepted (owner 18:40 EST, §23); OS-5 to OS-9 accepted (owner 18:49 EST, b136), each recorded in its lock-block owner-words field as the line of the named owner-words record that begins `OS-n =` for its own n, byte-equal; H1 refused while any is unfilled | owner |
| Previous-draft policy | repair request includes the previous answer verbatim, same in both arms; "excludes" in both if the code cannot (the engineering receipt selects, H2) | rule now; receipt before H2 |

H2 values: L_bill, F1, F2 (on the extraction log; before the first dev dispatch); dev-set log hash; F4 input cap, W and
grid end (final binary, before the first G1 receipt); C_dev, D, C, kappa, U, E_avail, n_G, g_max terms (F8, F5, F6); V
journal close; pacing re-evaluation; tool subset, Q9 thresholds and Q9 branch, Q9 reference-list hash, Q11 variant, previous-draft policy, pinned API/SDK
version, refusal signal, effort and thinking confirmation and status-feed name (census, F7, Q11 rule, engineering and
documentation receipts); ST's Annex F and G comments and dispositions file hash (§22, OS-7); salt commitment hash;
the revealed dev seed (§3.1) **[v7.0: b183-G3]**; all before the seal, disclosed.
### 23b. Order of operations and deviation log **[v6.5: b141-5] (RD)**
- Order: owner answers (done: 17:50, 18:03, 18:19; L6 confirmed 18:23; OS-1..OS-4 18:40) -> owner words on OS-5 to
  OS-9 (done: 18:49, b136) -> statistics reviewer and custodian sessions started, model id read from the models overview ->
  ST pre-H1 review, comments and dispositions file (§22) -> **H1** (lock block filled) **[v6.7: b158-S4, b158-OS]**
  (**[v7.0]** actors: grammar written by research and checked by RT, b183-G1; both sessions started by the PM,
  b183-G2; dev seed made and committed by the PM, b183-G3; H1 commit by research, b183-G4; manifest and extraction
  scripts written by EL and committed, b183-G5; model id read by EL, b183-G6; all before H1; **[v7.1]** roots record by EL under the §21 item 1 roots rule and
  RT roots-completeness check PASS, b194-C1, before H1) -> F0b-4 price receipt and V checks
  (L_bill probes first, MG-1101, pacing headers, refusal, effort and status-feed documentation) -> profile extraction
  (F1, F2) and evaluation writer and DW (parallel, isolated) -> C_dev, U_dev, D logged; pacing receipt at C_dev;
  dev-set log -> dev rounds -> final binary: F4 input cap, W, grid end -> G1 (<= 2 receipts), other F0 receipts ->
  pacing re-evaluation -> ST reads Annexes F and G -> **H2** -> seal -> H1 and H2 hashes published (L2, separately approved) -> pilot
  (owner-authorised) -> core -> extension -> last end record -> Q computed **[v6.6: b145-A1, b145-A7]**.
- **Deviation log** (one file, append-only, hashed at each entry): id; time (EST); trigger (§ and rule); what changed or
  happened; level (song, block, study); cells affected (ids, arms only in the restricted copy); who decided and which
  facts they had seen (exposure field); money effect (pot, micro-USD); disclosure text. Every §11 block- or study-level
  halt, billing pause, cancel, X draw, post-GO abort and post-H1 correction is an entry; a change to an H1 cell is
  never a deviation, it is a new design.
## 24. Change table
v6 rows: as v6 §24 (V, b103 §3.1); v6.1 and v6.2 rows: as v6.2 §24, unchanged. **v6.3 rows**: DF -> 12, 13, 13.1, 13.2,
14, 14.1, 20, 21, 23, 23a, 26; CT -> 1, 12, 16, 17, 18; ON -> 4, 23, 23a, 25, 26; SR -> 11, 20, 21, 23, 23a, 26. **v6.4 rows** (b126 notes): GM -> 11, 13, 23a; ZM -> 13.1, 14, 23, 23a.
**v6.5 rows**: OL -> 4, 10, 11, 13.1, 13.2, 14, 15, 18, 21, 23, 23a; b140-F1 -> 11, 13, 13.1, 21; b140-F2 -> 11, 13, 13.2,
21, 23a; b140-F3 -> 12, 13, 13.1, 13.3, 21, 23a; b140-F4 -> 14.1, 21, 23a; b140-F5 -> 13.2, 21, 23a; b140-F6 -> 3.1, 21,
23a; b140-F7 -> header, 23, 23a, Appendix Z; b140-F8 -> 13.1, 23; b140-F9 -> 11, 23a; b140-F10 -> 10, 11, 23a; b140-F11
-> 11, 18, 23a; b140-F12 -> 1, 11, 12, 16, 21, 23a; b140-F13 -> 25; b140-F14 -> 4, 6.1; b140-F15 -> 6, 11, 17; b140-F16
-> 12, Appendix Z; b140-F17 -> 21; b140-F18 -> 12; b140-F19 -> 13, 23, 23a; b140-F20 -> 11, 23a; b141-1 -> 14; b141-2
-> 11; b141-3 -> 4, 6.1; b141-4 -> 11, 13, 13.2, 23a; b141-5 -> 23a, 23b.
**v6.6 rows** (b145, b149): b145-A1 -> header, 9, 21, 22, 23, 23a, 23b; b145-A2 -> 23a, Appendix Z; b145-A3 -> 21, 25;
b145-A4 -> header, 14, Appendix Z; b145-A5 -> 13.3, 21, 23a; b145-A6 -> 13, 21, 23a; b145-A7 -> 11, 21, 23a, 23b;
b145-A8 -> 13, 21, 23a; b145-A9 -> 11, 21, 23a; b145-A10 -> 11, 21, 23a; b145-A11 -> 11, 13, 23a; b145-A12 -> 6, 23a,
25; b145-A13 -> registration only; b145-A14 -> registration only; b145-A15 -> 11; b145-P4 -> 13, 13.2; b149-E -> 9,
14.1, 16, 21, 23, 23a; b149-ST -> 14.
**v6.7 rows** (b158): b158-N1 -> 23, 25; b158-N3 -> 23a; b158-N4 -> 3, 5, 8, 23, 23a, 26; b158-N7 -> header;
b158-S4 -> 22, 23, 23a, 23b; b158-OS -> header, 23, 23a, 23b, 25; b158-r1 -> 12, 13, Appendix Z; b158-r2 -> 23a;
b158-r3 -> 11; b158-N2, b158-N5, b158-N6 -> registration only; RP-201-1 -> 25; RP-202-P5 -> 13, 21; RP-202-P3 -> 11, 13;
RP-202-F -> 21.
**v6.8 rows** (b164): b164-B1 -> 23, 23a, 23b, 25; b164-B2 -> 6, 23a, 25; b164-A1 -> 22; b164-A2 -> 23a, 25, 26;
b164-A3 -> 23a, 25; b164-A4 -> Appendix Z; b164-C1 -> 8, 23, 23a; b164-C2 -> 8; b164-C3 -> rule files only (q9-rule-v3
§13.4, q9-cases-v3 C21); b164-C4 -> 7, 18; b164-SE -> 25.
**v6.9 rows** (b169, b170; ruling §127): b169-C1 -> header, 6, 8, 23, 23a, 24, 25, 26, Appendix Z; b169-N1 -> 6,
rule file only (q9-rule-v3 §5); b169-N3 -> 6, rule files only (q9-rule-v3 §13.4, q9-cases-v3 C21); b170-C52 -> 6.
**v7.0 rows** (b183, b178 v2; ruling §130 and its addendum): b183-G1 -> header, 3.1, 23b, Appendix Z; b183-G2 -> 22,
23b, Appendix Z; b183-G3 -> 3.1, 23a, 23b, 26, Appendix Z; b183-G4 -> 23a, 23b, Appendix Z; b183-G5 -> 20, 21, 23b,
Appendix Z; b183-G6 -> 23, 23b, Appendix Z.
**v7.1 rows** (b194; ruling §134): b194-C1 -> header, 21, 23a, 23b, 26, Appendix Z; b194-N1 -> header, 25, Appendix Z;
b194-N2 -> header, 3.1, Appendix Z; b194-N3 -> header, 3.1, Appendix Z.
## 25. Non-writer PASS packets (per row group; b103 §3.4 step 8) **[v6.1: RT-20; v6.2: N6]**
The writer never reviews. Each reviewer records, per row, PASS or FAIL with the evidence path; prose alone closes
nothing. Every id of §24 belongs to exactly one group. **[v6.6: b145-A12]** **Scanned part**: every grep and count in
this table runs over the H1 bytes (§23a byte rule) **minus §25 itself**, so no check matches its own needle; a row that
names another scope states it. **Banned words** (vague frequency or status words, §23a): "rarely", "routinely",
"severe", "pending"; count in the scanned part = 0.

| Group (rows) | Reviewer | Pass condition (literal check: file, field, comparator) |
|---|---|---|
| Money: B2, M4, M13, m3, m4, m12, m13, m17, C-06, C-08, RT-1, 2, 3, 16, N5, ST-3, DF, **GM, ZM, b140-F1, b140-F2, b140-F3, b140-F19, b141-1, b141-4, b145-A3, b145-A5, b145-A6, b145-A8, b145-P4, b149-ST, RP-202-P5, RP-202-P3, RP-202-F** | EL, ST, RT, PM | **[v6.7]** RP-202-P5: §13 C row contains "settled B_ue plus w_ue of every unsettled"; held-w_ue cell-stop fixture PASS; RP-202-P3: §11 has the journal row at level study; fixtures stale lock taken over only after replay, unreadable journal = study-level halt with 0 sends PASS; RP-202-F: fixtures disk full, corrupt journal, killed child and counter overflow PASS, each with a halt and 0 sends after the fault; **[v6.5: b140-F13]** GM: ST recomputes g_max with each of the four terms from the H2 values and the registration string equals "g_max = 1 + X/max(20U, 2sU_dev, 16U_pilot, V)"; ZM: the §23 X row and the §23a F8 cell name option d only; count in the scanned part of each of "1,550,000", "25,200,000", "37,600,000", "40,400,000", "36,000,000", "48,000,000", "52,000,000" = 0 (the figures of the options not chosen; "1,500,000" is exempt because it is the r = 0 column of the §14 table); F1: fixtures "block start after an X draw refused" and "m17 rise = study halt" PASS; F2: fixtures late charge, uncovered report, held request, pause past T_pause PASS, L_bill value logged before first dev dispatch with its 4 probe ids; F3: V journal kappa(S+H)+R <= 5,000,000 at every transition, transfers out of V = 0, live-call count <= 20, every F0b live call has a V journal id; F19: H1 tax-basis cell present; b141-1: grep "120 unreachable" in the scanned part = 0 and "1,102,941" >= 1; b141-4 and b145-P4: every line of the scanned part containing "16U_dev" also contains "2sU_dev" or "s = 8" (count of lines without = 0); b145-A3: §21 item 3 and §23a F3 contain "billing pause" and the scanned part has 0 occurrences of "past T_b halts"; b145-A5: fixtures "pilot block start 16U one micro above 40,000,000 - V refused", "V block end release refused" PASS, pilot-pot journal shows S_V, H_V, R_V summed into it at every transition; b145-A6: V end-check log lists its own L_bill value with a timestamp before its close, and the 4 probe ids are the V block's first 4 dispatches; b145-A8: fixture "price change after the F0b-4 receipt, before H2 = study-level halt" PASS, and the H2 kappa and U_k grid equal the F0b-4 receipt values; b149-ST: ST recomputes floor((300,000,000 - D)/240) from the H2 D and, if §14.1 step (1) picked a C_k, n_G(k) >= 120 holds at that U_k; **[v6.3: DF]** F8 log time < first dev dispatch and < first G1 receipt; ST recomputes C_dev, D, E_avail, n_G from the dated price file (equal); fixtures PASS: dev round start one micro short of 16U_dev refused, any transfer out of D refused; journal transfers out of D = 0; §13 table: row count = 8 and, for each of the 8 names, count of definition rows = 1; grep "booked" in S/H/R definitions = 0; every §21 item 3 fixture status = PASS in the fixture log, including the three billed-check fixture ids (dispatch while open refused; early block start refused; open past T_b starts a billing pause, no halt); kappa table lists every class of the dated price file or an exclusion proof id; ST proof = numbered lemma list, each lemma re-run by EL against a named fixture id with PASS; key-lane headroom fixture PASS; provider-limit receipt status V or "absent"; §13 (ii) contains "No dispatch happens while any billed check is open" (string equal) |
| Guards: B1, M5, M9, M10, m1, m2, m7, m8, 82-X1, 82-m2, C-07, C-13, C-14, RT-4, 6, 7, 8, 9, 10, 11, 15, 18, N1, N3, N4, N9, N10, ST-1, ST-2, SR, **b140-F4, b140-F5, b140-F7, b140-F9, b140-F12, b140-F16, b140-F18, b140-F20, b145-A2, b145-A4, b145-A9, b145-A10, b145-A11, b158-N3, b158-N7, b158-r1, RP-201-1, b164-A2, b164-SE** | RT, ST, PM | **[v6.7]** b158-N3 and **[v6.8: b164-A2]**: every ⟨LOCK⟩ in the scanned part outside the lock block, except the one use in the §26 glossary entry for the term (exempt by name: it defines the placeholder and names no field), names a lock-block field (count of unmatched = 0) and the H1 blob still has it unfilled; b158-N7: header lines 1-13 contain 0 occurrences of "draft" and "not sealed" (case-insensitive); b158-r1: grep "(v6.4:" and "v6.3's" in the scanned part = 0; **[v6.5]** F4: F4 input cap, W and grid-end log timestamps < first G1 receipt, each with binary and input-schema hashes, equal in H2; F5: dev log shows the passing round id, both arms from that round and binary hash, fixtures "arms pass in different rounds" and "halted round" = not PASS; F7: count of cells without a literal in §23 and §23a = 0 (the L2, L3 and L6 cells hold the 18:19 literals); no Appendix Z item's text occurs above Appendix Z except as a pointer (reviewer diff); b145-A2: the H1 log line is string-equal to the §23a template with the commit and hex filled; an independent recomputation with `git cat-file blob` over the stated byte range gives the same hex; the blob has 0 CR bytes and exactly 1 line equal to the Appendix Z heading; diff of the last pre-lock draft commit vs the H1 blob above Appendix Z = the lock-block ⟨LOCK⟩ values only; the registration's H1 path string equals the §23a path; b145-A4: header lines 1-13 contain no g_max formula and no figure of the options not chosen; b145-A9: every outage restart log entry shows >= 24 h since the trigger, the feed check result and the start and headroom checks, issued by the script; fixtures "restart before 24 h refused", "study-level halt at 168 h" PASS; b145-A10: every branch-(a) decision is script-issued with a feed response hash (or branch (a) logged void), every cancel entry shows the canceller's Q and per-arm count access = 0 and the GO packet distribution list = {owner, custodian}; b145-A11: §11 table row "Billing pause past T_pause" has level "study"; F9: outage decisions in the log all script-issued (person field empty), Q-access log shows 0 Q reads before the last end record, any cancel entry has who/when/reason and the canceller's Q/per-arm access count = 0; F12: §16 t_a string includes "F2"; F16: grep "second pilot only" in the scanned part = 0; F18: GO record = G2 (a)-(c) values + receipt statuses only; F20: fixture "block start on a second key refused" PASS; **[v6.3: SR]** study-lane refusal fixture: 0 rerun and 0 key-switch dispatches, block reported truncated; H1: count of cells without a literal = 0 at H1 time; H2: every value lists formula id + input receipt hashes, count without = 0; pilot and main harness config hashes equal (EL); **[v6.7: RP-201-1]** abs(dstar_ST - dstar_r12) <= max(0.005, 3 x SE_r12) on each of the 120 b103 scenarios, SE_r12 = b103's Monte Carlo standard error of dstar_r12 at its n = 60,000 per row, computed by ST from b103's own simulation output, and the lemma abs(d\* - d) <= max(t_GEN, t_P+) holds on 120/120 rows; **[v6.8: b164-SE]** disclosed: the tolerance max(0.005, 3 x SE_r12) was set after the three rows outside 0.005 were seen (b164 §5; RP-201 handoff option 1); SE_r12 ranges 0.00184-0.00287 over the 120 rows; m1 thresholds re-run equal; m2 bound = 9; floor record 14:58 EST < F0b-4 receipt timestamp; G1 receipt <= 4/40 per arm; §14.1 log lists at most 2 C_k, each with n_G(k) and stop counts; an independent ST recomputation of F5 from the dated price file selects the same C_k; F1, F2, F4 log timestamps < first G1 receipt timestamp and F1-F4 values in H2 equal to that log; G2(a) OC table re-computed within 0.001; §16 G3 thresholds and denominator string equal to the H1 G3 cell; §16 saturation rule string equal to the H1 flag cell; fixture ids PASS: halted block reported truncated with unstarted pairs administrative missing (RT-4), N-exhaustion attempt, request-backstop and F4 token-cap trips as driver fault (RT-6), D1 grep = 0, in-flight-at-deadline booked deadline (ST-1); §16 prints Clopper-Pearson limits and the word "realized" (grep >= 1) |
| Endpoint: M2, M3, m10, m11, 82-M8, 82-m3, RT-5, CT, ON, **b140-F10, b140-F14, b141-2, b141-3, b164-B2, b164-C1, b164-C2, b164-C3, b164-C4, b169-C1, b169-N1, b169-N3, b170-C52** | Q9R, oracle-independence reviewer, ST | **[v6.9]** b169-C1: §6 and the §23a "Q9-Q11 rule files" row name `q9-rule-v3.md` and `q9-cases-v3.md`, the scanned part has 0 occurrences of "q9-rule-v2" and "q9-cases-v2", the lock-block fields "q9-rule hash" and "q9-cases hash" equal the sha256 of the git blobs of the v3 files at the H1 commit, and q9-rule-v3 §9 contains "Changing R, and re-hashing it, is not allowed"; b169-N1: q9-rule-v3 §5 bounds p by 1 <= p <= L - 1 and does not compare IOI_in of the run's first event, and Q9R's recomputation under it gives every q9-cases-v3 expected value; b169-N3: q9-cases-v3 row Q9-C21 and q9-rule-v3 §13.4 each list the same 15 near runs of length 8 and Q9R's recomputation finds exactly those; b170-C52: §6 contains "more than 16" and the Q9-C52 fixture's builder log shows the IOIs of RA events 2-8 plus the repeat gap summing to more than 16 grid steps; **[v6.8]** b164-B2: the lock block holds the six fields "q9-rule hash" to "q11-cases hash", each filled at H1 and equal to the sha256 of the git blob of the named §6 file at the H1 commit; §6 contains "a change after H1 is a new design"; b164-C1: §8 contains "no owner words" and q9-rule-v3 §12 makes the branch follow the Q9R record state at H2 (fixtures Q9-L09..L14 as expected); b164-C2: q9-rule-v3 §9 runs the screen on the final binary before H2 and its MG-060 row names the final binary hash; b164-C3: q9-cases-v3 row Q9-C21 has 9c = 0 and Q9R's recomputation agrees; b164-C4: q10-rule-v2 §8 and q11-rule-v2 §8 name G2(b) as their only no-go, and the Q10 and Q11 pilot dry-run fixtures (Q10-P01..P05, Q11 G01..G05) and sensitivity fixtures (Q10-S01..S04) give their expected values; **[v6.5]** F10/b141-2: §11 table has the content-refusal row (grep = 1); fixtures refusal signal -> Q = 0 no repair, refusal-like text -> repair path PASS; F14/b141-3: Q5 row of §6.1 contains "Onset rule"; fixtures boundary - 1 tick and velocity-1 PASS; F16 table contains the onset row; harness issue text for a silent span byte-equal in both arms; **[v6.3: CT, ON]** grep >= 1 each: "McNemar 1947", "Fagerland", "b98 part 2 §3", "study's own lemma", "Horowitz and Manski", "0.164"; onset fixtures PASS (a silent span fails; an onset on a span's first tick counts for it; a held note does not); count of handler outputs in R = 0; every planted defect fixture classified as expected; McNemar golden with f or g = 0 equal to the reference; threshold-move log entries each name a calibration run id; half-initiated pair fixture enters the bound tables |
| Arm fairness: M1, M7, M8, M12, m6, m9, m16, 82-M1, 82-M3, 82-M4, 82-m4, C-11, RT-12, RT-17, RT-19, N7, N8, N11, **b140-F11, b140-F15, b145-A7, b149-E, b158-r3** | EL, RT | **[v6.5]** F11: 429 fixture booked song-level provider-side, pacing fixture sends nothing while headers show no capacity, pacing receipt PASS, per-arm 429 and pacing-wait counts present; F15: grep "started" (case-insensitive) in §6, §16, §17 = 0; b145-A7 and b158-r3: pacing receipt log shows the C_dev evaluation timestamp < first dev dispatch and a re-evaluation entry < H2 that compares the last dev-round header limits with the rate at the chosen C, both PASS; b149-E: every serialized request of both arms has the effort field = "medium" and the same thinking field (byte-diff of these fields across arms = 0), the F0b-5 documentation receipt lists the pinned id, effort medium and adaptive thinking, and the extraction log lists the effort value counts; reconciler input schema has no arm or Q field; each census fixture PASS; byte-diff of the two fixed system texts = {tool list, one GEN sentence} exactly; F16 table byte-equal in both; §10 and b98 P5 §2 cite the §11 list (grep); dev change log: every entry typed "bug fix" with a fixture id and arm-only/shared field, iterations <= K, both arms same iteration count; per-arm fix counts present; §16 per-arm list contains "N-exhausted" and "assigned-policy-failure" (grep >= 1 each); G1 path spec identical in both arms (byte-diff = 0); grep "x 4/3" and "<= 9 per window" = 0 |
| Writer isolation: M11, m5, m14, m15, 82-m6, 82-m7, RT-23, **b140-F6, b183-G1, b183-G3, b194-N2, b194-N3** | CU | **[v7.1]** b194-N2: DW's input log shows the seed input as a file of size 32 bytes, and DW's logged seed input hash, the lock-block field "dev seed commitment hash" and CU's recomputation are each the sha256 of the same 32 raw bytes (CU decodes any hex rendering to bytes first; a hash of hex text = FAIL); b194-N3: the PM's seed log in use has exactly 1 draw entry (EST time and commitment) dated < H1 timestamp; any earlier seed log is marked void and both of its draw times and commitments are in the H1 record; draw entries dated > H1 timestamp = 0, and any such entry is a deviation-log entry and this check is FAIL; **[v7.0]** b183-G1: §3.1 contains "Grammar writer"; the grammar input log names research as writer and lists only the F16 table, the originality rules and §4 (0 unlisted inputs); RT's grammar check record is PASS, dated < H1 timestamp, and RT is not the grammar's writer; sha256 of the grammar file = the lock-block field "grammar hash"; b183-G3: §26 has exactly 1 entry for "dev seed"; the PM's seed log time < H1 timestamp; the seed in the H2 record is 32 bytes and its lowercase hex sha256 equals the lock-block field "dev seed commitment hash" and DW's logged seed input hash; **[v6.5: b140-F6]** DW: access and input logs vs the frozen list, 0 unlisted inputs, 0 evaluation briefs seen; H1 timestamp < DW's first input timestamp; dev-set log timestamp < first dev dispatch; DW session id != evaluation writer id and not a design author; access and input logs vs frozen list: 0 unlisted inputs; H1 timestamp < writer's first input timestamp; pool counts 150 + 8 + 20 = 178 (or the sealed short count with reason); H2 timestamp < seal timestamp < pilot timestamp; salt commitment hash present in the H2 record; L-brief cross-ref resolves |
| Timing: M6, RT-13, RT-14, RT-21, N2, N12, **OL, b140-F8, b140-F17, b141-5, b145-A1, b158-N1, b158-S4, b158-OS, b164-B1, b164-A1, b164-A3, b183-G2, b183-G4, b183-G5, b183-G6, b194-C1, b194-N1** | RT, PM | **[v7.1]** b194-C1: the roots record names EL as writer and is committed < H1 timestamp; the lock-block field "manifest roots" is byte-equal to it; it lists classes (a)-(d) of the §21 item 1 roots rule in that order, one (class, root) pair per class, root "none" only for a class with 0 committed request-record files with mtime < T_cut; RT's roots-completeness record is PASS, dated < H1 timestamp, lists every RC1 lane of the 7A key mapping and of each key's lane log (lanes without a class = 0, lanes with more than one class = 0) and counts 0 committed request-record files with mtime < T_cut outside their class's root, and RT wrote neither the roots record nor the manifest script; b194-N1: the H1 record lists, for every commit from v6 to the H1 commit that touched a `b105/part-1-design-v*.md` file, the commit id, its git author and committer and whether it is on the first-parent line of the research branch; PASS iff every listed commit is on that line, ST's access log shows 0 PM text other than the logged start message, and the H1 record states the claim "the PM wrote no design text" against this list; the record also states that the sessions on this machine commit under one shared git identity, so the author field alone does not tell sessions apart (disclosed limit of this check); **[v7.0]** (RT checks each item that names the PM as actor) b183-G2: ST's access log shows the session started by the PM after the owner-words commit timestamp and before the H1 timestamp, the start message's sha256 logged, and that message holding only the design path, the §22 section list and the b103 and b113 file paths; b183-G4: the H1 record names research as the committer, and RT's recomputation of each of the 24 lock-block values from its §23a source equals the filled value (24 of 24); b183-G5: the manifest script's record names EL as writer, its sha256 = the lock-block field "manifest-script hash", and RT's check record (roots, mtime < T_cut, no hand selection) is PASS and dated < H1 timestamp; b183-G6: the model-id read log names EL as reader, the saved page's sha256 and EST read time equal the lock-block values beside "model id", and the reader is neither RT nor PM; **[v6.8]** b164-A1: §22 contains "(OS-7, §23a)"; **[v6.7: b158-N1; v6.8: b164-B1]** OL: in the §23 table, every second-column cell other than "none (research row)" and the L6 confirmation cell is string-equal (whole cell, after stripping the one space on each side) to exactly one line of `b136-h1-literals.md` at the H1 commit (X exposure = the 18:03 line; L2, L3, L6 = the 18:19 lines; OS-1..OS-4 = the 18:40 line), and every line of b136's 17:50, 18:19 and 18:40 code blocks (b136's first three code blocks, 12 + 3 + 1 = 16 lines; the 17:50 block holds the 18:03 X exposure line) occurs in exactly one such cell (16 cells); b136's 18:49 code block is outside this check: its OS-5..OS-9 lines fill the five lock-block fields "OS-5 owner words" to "OS-9 owner words", one line each, and its T1-T6 line is outside this design (no §23 cell, no lock field); the L6 confirmation cell contains `"Keep medium"` and `2026-12-10 18:23 EST`, both substrings of b136's 18:23 line; **[v6.7: b158-OS]** the lock-block fields OS-5 to OS-9 owner words are filled and each is string-equal to one line of the named owner-words record at its named commit, whose timestamp is < the H1 timestamp, and **[v6.8: b164-A3]** the line in field "OS-n owner words" begins `OS-n =` for its own n (5 fields, 5 distinct lines); **[v6.7: b158-S4]** the statistics review file is in the H1 commit, its sha256 equals the lock-block value, it lists ST's comments on §3-§18 and §21 with a research disposition for each, and an Annex F and G comments file hash is in H2; b145-A1: the lock block's statistics reviewer session id, custodian session id and model id are filled, the reviewer session's access log shows 0 contacts with a design writer, the model id equals the newest Opus id on the logged models-overview page, and the H1 and H2 hash publication timestamps < first paid pilot send timestamp; F8: X exposure field = the 18:03 literal and the research context note present beside it (grep "disclosed-context note" = 1), checked against the PM context log times (15:58, 17:43); F17: manifest = output of the H1-hashed manifest script over the ⟨LOCK⟩ roots, every listed mtime < T_cut; b141-5: H1 timestamp < F0b-4 receipt timestamp; deviation log present with the §23b fields; every principle row and X dated < F0b-4 receipt timestamp and < H1 timestamp; each owner row has an exposure field filled (yes/no + facts), the X row's price-knowledge field included; extraction log: script hash = H1 script hash, fields read = {output_tokens, latency_ms, effort}, manifest hash and T_cut equal to H1, T_cut < H1 timestamp, 0 status/Q/lane/arm fields read, extractor id not in the v6-v6.2 author list, published values = n, p50, p90, p99 and the effort value counts only; fallback used iff n = 0 |
| Notes: n1, n2, RT-20, RT-22, N6, ST-4, **b140-F13, b145-A12, b145-A13, b145-A14, b145-A15, b158-N2, b158-N4, b158-N5, b158-N6, b158-r2, b164-A4** | ST, RT | **[v6.8]** b164-A4: Appendix Z (outside the hash) names "§25 preamble" for the moved ban sentence; **[v6.7]** b158-N2: the registration's no-go list does not contain "not published"; b158-N5: the registration's H2 template line names "effort and thinking confirmation" and "status feed"; b158-N6: every option the registration places in Appendix Z occurs in Appendix Z; b158-N4: grep "freeze record" in the scanned part = 0; b158-r2: §23a names "§25 preamble" for the banned words; **[v6.5: b140-F13]** every v6.5, v6.6, v6.7, v6.8, v6.9, v7.0 and v7.1 id of §24 occurs in exactly one group (GM, ZM in Money); b145-A12: each grep of this table run over the scanned part gives its stated count, and the banned-word count = 0; b145-A13: the registration names no role other than drums; b145-A14: the registration's no-go list reads "G1 fail at every C tried (<= 2)"; b145-A15: the X-draw and m17 rows of §11 both carry (RD); v6.5 glossary terms (V pot, L_bill, T_pause, billing pause, study-level halt, outage, study cancel, refusal signal, pacing, DW, dev-set log, ⟨LOCK⟩, Appendix Z, RD, initiated) and v6.6 terms (byte rule, lock block, scanned part, the freeze, statistics reviewer, V retained, outage restart, status feed) and v6.7 terms (owner sight, owner-words record, statistics review file) and v6.8 terms (Q9-Q11 rule files, automatic Q9 fallback) each count of §26 entries = 1; grep in b98 P2/P4: no "T" arm label; I label present; for each term in {draft-safe reading, Q11 integrity, W-bound stop, double-halt, driver fault, prefix-equivalence mocks, analysed pairs, H1, H2, D1, D2, manifest, T_cut, F1-F8, L-N, L-profile, dev pot D, onset span, study lane}: count of §26 entries = 1; each id in §24 occurs in exactly one §25 group (count = 1 per id); ST-4 notes present (grep "both arms at p", "0.47-0.50", "(360,000,000 - X - D)/200") |
## 26. Glossary and receipt map **[v6.1: RT-22; v6.2: N6]** (I where marked; source b98 part 1 v5 unless noted)
- **draft-safe reading**: read-only GEN tools over the current draft snapshot; no metric, evaluation or validation output.
- **Q11 integrity** (route-appropriate model-answer integrity): the final answer reached the harness through the route's
  wire schema unaltered and attributable to the model (b98 part 4 §3).
- **W-bound stop**: a ceiling stop where w_ue(next) exceeded the remaining C though the realized B_ue would have fitted.
  **double-halt** (I, b82 82-m4): one cell meeting two stop conditions at once; counted under the first in §11 order,
  the second logged. **driver fault**: a stop caused by the study's own harness or driver (backstop trip, §10).
  **prefix-equivalence mocks**: mock replays showing a capped run equals the uncapped run's request prefix up to the cap.
- **analysed pairs**: core pairs with both cells initiated (§16). **H1 / H2**: the two §23a hashes. **D1 / D2**: §1
  conditions (ST b113 §4-5). **manifest / T_cut**: §21 item 1. **F1-F8**: §23a formulas. **L-N / L-profile**: §16.
- **[v6.3]** **dev pot D** (F8, C_dev, U_dev, r, s, dev round): §13.2. **onset span**: §4. **study lane**: §11 SR.
- **[v6.5]** **V pot**: verification pot, §13.3. **L_bill**: billing posting-lag allowance, F3, §13.3. **T_pause**: 168 h
  limit of a billing pause, §13. **billing pause**: suspension of dispatch while a billed check cannot close, §13.
  **study-level halt**: a halt after which no block of any kind starts, §11. **outage**: §11 F9 definition. **study
  cancel**: §11 F9 definition. **refusal signal**: the pinned API's refusal stop_reason, §10. **pacing**: pre-dispatch
  wait on rate-limit headers, §11. **DW**: dev-brief writer, §3.1. **dev-set log**: dev brief ids and hashes, §21 item 2.
  **⟨LOCK⟩**: the placeholder of a lock field, filled only in the lock block at the H1 lock, §23a. **Appendix Z**: unhashed record of options and superseded text.
  **RD**: research's reversible default, listed for the owner. **initiated**: §6 (the only cell boundary term).
- **[v6.6]** **byte rule**: the H1 byte definition, §23a. **lock block**: the list of lock fields, §23a. **scanned
  part**: the H1 bytes minus §25, the scope of every §25 grep. **the freeze**: the H1 lock commit, in the L2 and L6
  literals (OS-1) and everywhere else in this design, §23, §23a **[v6.7: b158-N4]**. **statistics reviewer**: the L2 session that acts as ST, §22, §23. **V retained**: V's unspent remainder stays
  booked to V, §13.3. **outage restart**: the rule for the next block after an outage halt, §11. **status feed**: the
  provider's machine-readable status source named in the F0b-5 receipt, §11.
- **[v6.7]** **owner sight**: the OS-1..OS-9 table of research-added obligations, §23a. **owner-words record**: the
  dated file and commit holding the owner's words on OS-5..OS-9, named in the lock block, §23a.
  **statistics review file**: ST's pre-H1 comments with research's dispositions, committed in the H1 commit, §22.
- **[v6.8]** **Q9-Q11 rule files**: the six q9-q11 files named in §6 (q9 v3; q10, q11 v2), whose sha256 values are
  lock-block fields, §23a **[v6.9: b169-C1]**. **automatic Q9 fallback**: 9c descriptive in both arms when no Q9R PASS on Q9-1..Q9-3 exists before H2, §8.
- **[v7.0: b183-G3]** **dev seed**: the 32 random bytes that fix DW's grammar choices, made and held by the PM, committed
  by their sha256 in the lock-block field "dev seed commitment hash" and revealed in the H2 record, §3.1.
- **[v7.1: b194-C1]** **roots record**: EL's committed list of (class, root) pairs made by the §21 item 1 roots rule,
  copied byte for byte into the lock-block field "manifest roots", §21 item 1.
- Reviewers (I, per b98 §22 roles): EL engineering lead; ST statistics; RT red team; CU custodian; Q9R Q9 reviewer.
- Receipts (I; R7 table r7.md:30-36 not re-read): F0a-1 census design (item 4); F0a-2 writer rule, H1 and H2 (item 6);
  F0b-1 GEN adapter and census (item 4); F0b-2/3 sidecar, oracle, dev set (item 2) and money fixtures (item 3, with
  F0b-4); F0b-4 prices, C, G1, profile extraction (item 1); F0b-5 MG-1101, effort and thinking confirmation and status
  feed (item 5).

## Appendix Z (not hashed)
Outside the H1 bytes (§23a). Kept for the record only; no operator may apply any text below. **[v6.5: b140-F7]**
- **Dev-pot options not chosen** (v6.4 §14, owner chose (d) at 17:50 EST; figures as v6.4, V b132):
  - **Floor check**: r = 2 has a feasible C at U 1.25 (100; 120 unreachable), **not at 1.50** (80); no r >= 1 at s = 8,
    X 60,000,000 funds 1.50, so §14.1 picks a smaller C (more G1 stop risk). To keep 1.50 something gives (**owner, with
    X, before the F0b-4 receipt and H1; b121 item 1**; n_G at 1.50 / 1.25, g_max): (a) X 36,000,000, r 1: 100 / 120, 2.2;
    (b) s 4 (pass >= 1 of 4 per arm), r 1, X 48,000,000: 100 / 120, 2.6; (c) pilot pot = 16U, r 1, X 52,000,000: 100 /
    120, 2.73; (d) **research default**: lower edge (r 2, X 60,000,000, 3.32). (a), (c) thin X; (b) weakens the dev check.
  - **[v6.4: ZM]** **Zero margin**: (a)-(c) each put the floor edge at exactly **1,500,000** micro-USD (U 1,500,001 gives
    n_G 90), so any m17 price rise at U 1.50 halts (§14.1 N10 (i)), and (c) needs the §13.1 amended formula. **Margin
    variants** (edge 1,550,000, i.e. U may rise 50,000 micro-USD, 3.33%, above 1.50 and keep n_G 100; 1,550,001 gives 90;
    n_G at 1.50 / 1.25 stays 100 / 120): (a') X **25,200,000**, r 1, g_max 1.84 at U 1.50 (costs 10,800,000 of X, g_max
    -0.36); (b') s 4, r 1, X **37,600,000**, g_max 2.25 (costs 10,400,000 of X, -0.35); (c') pilot pot 16U, r 1, X
    **40,400,000**, g_max 2.34 (costs 11,600,000 of X, -0.39). Edge formula: X <= base - k x 1,550,000 with (base, k) =
    (360,000,000, 216) for (a'), (360,000,000, 208) for (b'), (400,000,000, 232) for (c'). g_max truncated to 2 decimals
    (V, `python -I` scratch, exact integers and Fraction). The owner names the variant with the option; (d) is unchanged.
- **v6.4 §13.1 ZM amendment for option (c)**: "If the owner picks §14 option (c), the pilot pot becomes 16U ... and the
  formula is amended to E_avail = 400,000,000 - 16U - X - D (n_G >= 100 iff U_dev <= (400,000,000 - X)/(200 + 2s + 2sr)
  at U = U_dev; s 8, r 1: /232)". Not applicable: option (d).
- **v6.4 §10 N = 4 paragraph**: N = 4 only by the owner before H1, both arms: 192 requests per song, rho 192, W
  recomputed (grows by more than 4/3), F4 output 576,000, fixtures cover 192 with no stale "144", G1 paths at N = 4, C
  grid, U and n_G recomputed, MG-1101 covers request N. Not applicable: N = 3 (owner 17:50).
- **v6.4 §13.2 stale worst case**: "up to K rounds (OWED; research 3): worst case 48U (72,000,000 at U 1,500,000)".
  Superseded: K = 3, dev spend <= D = 32U_dev (41,379,296 at the edge).
- **v6.4 OWED rows** (§4 onset yes/no, §10 content refusal, §18 clustering, §21 K, §23 V3-2/extension/retry/V4-4
  exposure/X, §23a content refusal/K/clustering/onset/X): all replaced by the owner literals of §23.
- **v6.4 extension options B and C** (§15): B only with independent coverage verification; C no extension. Not chosen.
- **v6.4 §12 second-pilot sentence** ("A second pilot only on owner authorisation within the remaining total, E_avail
  reduced and n_G recomputed"): deleted (b140-F16).
- **v6.4 §11 "billed check open past T_b = block-level administrative halt"**: replaced by the billing pause (§13).
- **v6.4 pilot-pot condition** "16U <= 40,000,000 iff U <= 2,500,000": replaced by 16U + V <= 40,000,000 (U <= 2,187,500).
- **Superseded owner literal** (b136): "X exposure: no; facts: none; recorded 2026-12-10 17:50 EST" (restated 18:03).
- **[v6.6: b145-A4]** **v6.4/v6.5 header history** (removed from the hashed header): "GM g_max uses the largest
  unchecked block exposure max(20U, 16U_dev, 16U_pilot)" (v6.4 form, without V; governing form in §13 and §23a F6) and
  "ZM owner options (a)-(c) state their zero margin at the 1,500,000 edge and a 1,550,000-edge variant with its cost".
- **v6.5 H1 log string** (superseded by the §23a byte rule): "H1 = sha256 of agents-1210b/b105/part-1-design-v6.5.md[1..Z)@<commit>".
- **v6.5 legacy-row text** (superseded by the 18:19 owner literals): L2 "Research proposal: as v4", reviewer "named by
  the owner before freeze", publication a separate later approval; L3 research proposal; L6 "effort as the owner sets it
  (b47 recommended low)"; and the v6.5 §23/§23a cells that asked for these literals before H1.
- **v6.5 §11 row** "External lane block; billing pause past T_pause" at block level: split; the pause row is study-level
  (§11, b145-A11).
- **v6.5 §21 item 3 and §25 Money fixture** "check open past T_b halts the block": replaced by the billing pause (b145-A3).
- **v6.5 ban sentence** in §23a (the four banned words inline): moved to the §25 preamble (b145-A12; wording fixed in
  v6.8, b164-A4).
- **Note for engineering (b145-A2; research does not edit it)**: add a `.gitattributes` rule such as
  `docs/lab/research-review-audit/agents-1210b/b105/*.md text eol=lf` so working-tree copies on Windows
  (`core.autocrlf = true` in this checkout) also hold LF and a by-hand hash of a checkout matches the blob. The byte rule
  does not depend on it: H1 is always computed from `git cat-file blob`.
- **[v6.6: b149-E]** b149 option table (G1/dev fail at C_dev): effort low (not chosen; owner kept medium at 18:23),
  lower per-song caps (no help), and the 1,550,000-edge variants above; none restores 120 pairs.
- **[v6.7: b158-r1]** History figures moved out of the hashed text: §12 "(v6.4: U <= 2,500,000, V, b103 §1.6)" and
  "idle remainder ... (v6.4: 19,310,352)"; §13 "(v6.3's 1 + X/(20U) would have stated 4.00 at U 1,000,000)".
- **[v6.7: b158-N7]** v6.6 header line 1 "design draft v6.6 ..., not sealed" and the sentence "**Draft, not a
  protocol**: registers, seals, allocates, spends and edits nothing" (replaced by a neutral title and status sentence).
- **[v6.7: b158-N1]** v6.6 §23 cells that paraphrased the 17:50 literals (X with "the" and grouped digits; dev pot
  without its time; onset as "(§4 definition; part of Q5)"; retry with an inline marker) and the two-column §23 table:
  replaced by whole b136 lines with a separate Note column.
- **[v6.7: b158-N4]** v6.6 "freeze record" for the salt commitment (now the H2 record) and "before freeze" for 9c
  fairness (now before H2).
- **[v6.8: b164-A2]** v6.7 §23a wording replaced so the placeholder token appears only in field uses and the glossary:
  "The only difference between the draft and the H1 blob above Appendix Z is the [token] values in the lock block
  below", the heading "[token] outside the lock block" with "every other [token]", and "the [token] fields ... each
  [token] value below"; §26 "the fields filled at the H1 lock" and "the list of [token] fields".
- **[v6.8: b164-C1]** v6.7 §8 "dated before the pilot" and the §23 Q9 fallback note "decided before the pilot": the
  fallback is now automatic at H2 (q9-rule-v3 §12); v1 `q9-q11/q9-fallback-record.md` (owner-words branch) unused.
- **[v6.8: b164-B1]** v6.7 §25 OL wording "every line of b136's three code blocks", written before b136's 18:49 block.
- **[v6.9: b169-C1]** v6.8 named `q9-rule-v2.md` and `q9-cases-v2.md` (§6, §8, §23 Q9 fallback note, §23a F7 and
  "Q9-Q11 rule files" rows, §24 b164-C3 row, §25 Endpoint, §26 "six q9-q11 v2 files", this appendix's b164-C1 entry);
  replaced by the v3 files (ruling §127); the v2 files stay unedited.
- **[v7.0: b183-G1, b183-G2, b183-G3, b183-G4, b183-G5, b183-G6]** v6.9 named no actor for the grammar text, the
  ST session start, the dev seed (content, maker, holder, reveal time), the H1 commit, the manifest script or the
  model-id read (b183 4.2-4.8; ruling §130 and its addendum; b178 v2 rows 1, 3, 5-9, 23, 24). v7.0 names them in
  §3.1, §20, §21 item 1, §22, §23 L6, §23a, §23b and §26; no owner cell, lock-block field or owner obligation changed.
- **[v7.1: b194-C1, N1, N2, N3]** v7.0 left the manifest roots to research's choice (§23a G1 row "Fixed by: research"),
  and RT checked only the files under the given roots (b194 C1, present since v6.9, the same in both arms); v7.0's change
  list said the manifest script "keeps file selection away from design authors", which held for the script only. v7.1
  fixes the roots by the §21 item 1 roots rule (classes (a)-(d)), adds EL's roots record and RT's roots-completeness
  check before H1, and leaves T_cut research's choice, bounded by "already past at H1". v7.0 text "The seed is never
  re-drawn." now reads "The committed seed is never re-drawn."; v7.1 adds the raw-byte seed hash (N2), the one-draw log
  rule (N3) and the git-author list for design commits (N1). No owner cell, lock-block field or owner obligation changed.
