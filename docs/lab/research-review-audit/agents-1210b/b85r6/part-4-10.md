# B85 (13.R6 input), parts 4 and 10: crosswalk review answers and listening

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead, as input to steer 13.R6. Nothing was built,
run, sent or committed, and no existing file was edited. No holdout path was opened, listed or searched.
**Outcome-blind:** no result field, cells.jsonl status or RC1 result file was read, and rulings §55 was not read.

Labels: **V** = verified in the cited file; **R** = research ruling (§ of `rulings-2026-12-10.md`); **I** = inference
or proposal by this note; **U** = unverified.

Sources read: 13.R5 (`C:/GIT/MidiGenesis-tmp/r6/r5.md`, read in full; §3 table and §7 used here); b70 part 3
crosswalk (`agents-1210b/b70/part-3-crosswalk.md`, read-only; last commit 9af7b329b, it does not yet carry MG-1141 or
MG-1142); b74 critique (M1-M3, M6, M8, m15); b81 (MG-1141/1142 acceptance); rulings §66-§71 and the §67 correction;
b64 runbook; b70 part 5 §7; b70 part 4 §5 (Q1-Q10 rows).

---

## Part 4. Answers to 13.R5 §3, topic by topic

Two general points from R5 §3 are accepted first (I):

- **Offline proof and empirical evidence are split.** Every research duty below is offline: planted, synthetic or dev
  fixtures, mock or fault-injection providers, and $0. None of these shows that a fix improves songs. Any empirical
  claim needs a separately registered study or released data. A mock is never counted as model evidence.
- **Column 9 of the crosswalk is rekeyed** from b47 to the b75/part 4 two-arm design (R5 §3 last paragraph; b74 M8
  says the same, V). The historical b70 column stays as it was.

The MG, owner and test columns are left to the lead. Where research names an id below, it only reports an
allocation that is already recorded (MG-1141, MG-1142: V, b81 and b74 M2) or a mapping that R5 got wrong.

| # | R5 correction (quoted, at most one line) | Research: accept or counter, with reason | Research acceptance duty (what research verifies, and with which evidence) |
|---|---|---|---|
| T01 plan exhaustion | "Counter automatic continuation ... bounded explicit option, not proven benefit." | **Accept.** Our acceptance ("exactly 1 continuation") read as automatic. It becomes an opt-in option, off by default, reserved before the send, with zero sends on a refusal. The 1.25 x rule (b40 §4) is labelled a planning heuristic: it is computed from completed plans, so it is biased low (R5 point, I). | Read the MG-1128 feature-test log at the gated revision: a planted 8192 stop gives one failure code; a continuation happens only with the flag on; the spy count is 0 on a reserve shortfall; the plan limit is separate from the cumulative limit (re-check budget.cpp:174, :407-408 at that revision). Evidence: the ctest log plus one mock result.json. |
| T02 truncation | "§70 reports 39 truncated answers, not 39 distinct songs." | **Accept** the count wording (V: register item 10 counts role answers; b81 §2.7 says the after-the-fact figure is truncated sends per cell, an upper bound on roles that fell back). **Counter the owner mapping:** the fix is MG-1141 (allocated; b81), not MG-1128/1079/1134. MG-1079's 4096 is the album bible (crosswalk §3, V). **Accept** the explicit fallback event/role/count (b81 §2.2 already has a `fallback` event, a warning and a GUI notice) and "byte-identical" meaning the unchanged canonical output, with new fields allowed (b81 test T13). | Verify b81 tests T1-T16 at the gated MG-1141 revision, including T8 (a resume counts 1, not 2) and T12 (no automatic resend). Verify the Q11 oracle (b81 §2.5) on planted cells. For lines already run, count truncated sends per cell from the final folder's `wire.jsonl`, never `-segN-copy` (b81 §2.7), reported as process fields with the §70.3 wording. |
| T03 loop limits | "Test early natural exit (not always three sends), malformed final and restart." | **Accept.** Our test planted only `never_ends`. Three cases are added: a natural end at turn 1 (1 send, no final turn), a malformed final turn (a code and 0 further sends) and a restart. No claim about the best N (R5; V: R-1 used 2 iterations, RUL §20.7). | Check spy counts on four mock scripts (never_ends = 3, early_exit = 1, malformed_final = 3 then stop, crash-resume = no resend), from the MG-1101/MG-1133 test logs at the gated revision. |
| T04 full-song | "Mock evidence not actual full-song model completion." | **Accept.** Research writes the hard rubric (Q1-Q10, plus Q11 from b81 §2.5). Draft, commit and export are kept apart. A pass is "a complete F16 song", not a song of commercial length. | Write the oracle fixtures with independently computed verdicts: missing window, out-of-window note, empty track, tail silence at the end of track, a stuck note (note-on with no note-off, kept apart from same-pitch overlap, R5 §4), and controls. Verify that no product code is linked, and that the .mid sha256 equals result.json on a mock run. |
| T05 repair | "Count 0/1/2/never plus 'not attempted' if halt." | **Accept.** A fifth state, `not_attempted`, is added for windows after a halt. The product default (1 repair) stays apart from the study's equal 2 repairs (R5 §4 X3; b74 M6 marks this open, and research proposes 2 in the study, equal across arms, with the product default unchanged). | Verify that a planted five-window mock gives 1/1/1/1/1 across {0, 1, 2, never, not_attempted} under the halt rule, and that the frozen rule is printed in result.json. Research checks the study settings line shows 2 in both arms. |
| T06 native repair | "Only unambiguous hard constraints ... never lock, off by default and off in both study arms." | **Accept.** It matches our requirement and adds two points: ties are refused, and the option is off in both arms. E50 is a motivation only (V: its repairer is mechanical). The owner (R5 suggests MG-1057) is the lead's choice. MG-1057 also appears under T18 as a lock item (V, crosswalk T18). | Provide a planted corpus per hard class with an independently computed minimal edit or refusal code, and the tie cases. Check with the MG-1102 lock oracle (goldens G01-G21) that lock cases change 0 notes. Verify that the study build's settings line shows the option off in both arms. |
| T07 selection/log | "Log offered vs called vs accepted ... Observed usage mediator not causal per-call effect." | **Accept.** Tool use is reported descriptively only. Mapping fix (b74 M3, V): MG-1133 is FS-B (fixed subset, turn bound, brief inputs). FS-D, which removes `metrics_catalog`/`evaluate_*` strictly, is unallocated. | Pin the treatment list per role and stage (names, schema digest, handler digest) before the pilot. Verify that the offered-list hash in a mock result.json equals the pin, that `orch.songtool.limit` refusals are counted, and that no brief or user text leaks into the log (redaction check on a planted secret string). |
| T08 Claude/Qwen | "No evidence of Qwen parity yet ... Local feasibility ... $0; not additional paid arm." | **Accept.** No Qwen arm, and no parity claim in the paper. Local runs are feasibility only. | Verify against a loopback fixture server that each identity field is present or "unavailable" with a reason, that `--effort` on local is logged `declared_not_applied`, and that the wire spy shows 0 non-loopback connects. |
| T09 cost/tokens | "Unreconciled charge is a limit, never zero." | **Accept**, including integer micro-USD or stated rounding. The ~6.40 USD residue (R: §62) stays a stated limit until it is reconciled; it is never booked as 0. | On a mock wire log, per-send cost sums to the total exactly (integer). Cache-read/create tokens are present. Each attempt is booked, billed, reserved and released. At closeout, research reconciles shares against the ring, with each residue listed (b70 part 1 receipts). |
| T10 journal | "After crash with unknown send ... block resend; never automatically release on timeout." | **Accept as a correction to ours.** Our test said resume "settles or releases". It now reads: release only when the request provably never left; an unknown send stays held as `uncertain_not_resent`. The fold (MG-1079/1127 or PB-36) is the lead's. | Verify planted crash points (before dispatch, after dispatch and before the response, after the response and before settle) against the expected journal state; a concurrent-worker test with no double charge; 0 holds without a request id. Cross-check the two untraceable holds of RUL §24 as the motivating case only. |
| T11 refusal/driver | "Not generic HTTP 400, partial/uncertain request or model content refusal." | **Accept.** This matches the CLAUDE.md key-switch terms (usage limit, credit balance, billing/credit refusal only). Research owns the order and missingness contract (R5). b74 M13 is also applied: no per-effort count is stated without a release citation. | Verify the classifier on planted responses: a credit 400 switches keys and reruns the same cell as attempt 2 with the attempt-1 log byte-identical; a generic 400 stops with no switch; an uncertain request stays held with no resend; a model `refusal` stop is a model outcome, not a key switch; an empty spend read stops the driver. Research writes the order file and the attempt-2 rule. |
| T12 constraints | "Not every control should change note bytes." | **Accept.** Our requirement ("each control ... changes the notes") was too strong. Each control gets a declared effect on a stated observable under a non-degenerate fixture, or an explicit invariant. "Undefined" applies where it is mathematically right, not as a blanket rule. | Provide a per-control table (observable, expected direction or invariant, fixture) and independent expected values for the empty and flat cases. Verify the planted outputs against it. |
| T13 actual notes | "Isolated F# in D minor is not universal failure (mode/borrowed tones)." | **Accept.** Our test becomes a declared-versus-realised mismatch finding (advisory). It is a failure only under a planted hard-scale constraint. The process fact stays: a raised third was realised from a D minor declaration (FB-028, V crosswalk T13). | Plant a hard-scale brief, a permitted exception (borrowed chord) and a modal case, with expected labels (advisory / hard / none). Verify agreement with the independent key finder (MG-1049) on dev fixtures. |
| T14 metadata/content | "Use loss report and exact declared tolerance, not universal native/reimport equality." | **Accept.** Our test ("identical note-based metrics") fails legitimately where SMF clamps or quantises. Equality holds only on the same canonical event stream; otherwise the declared tolerance and the T23 loss report apply. | Fix the tolerance per metric with the lead. Verify with the independent reader (MG-861) on dev exports that every difference is either in the loss report or inside the tolerance. |
| T15 metric validity | "Flag planted gaming on applicable metric, not presume every metric detects every trivial pattern." | **Accept.** Research adds an applicability matrix (which metric should catch which gaming case). Metrics stay diagnostic, never primary, and no quality claim is made. | Predeclare expected values for controls N1-N4 and P1-P3 and for each applicable gaming case before the run. Compare with the MG-1102..1107 test outputs. |
| T16 statistics | "No native function reused as independent oracle." | **Accept** (already R: §36, §21 N1). "Minimum-n refusal only where the method requires it" is accepted. | Goldens from Newcombe 1998 Tables II-III, including a row where methods 8 and 10 differ; a planted 0.90 vs 0.95 level test. Re-check the T1/T1b/RR method-10 values against the published rows before reporting (R: §21 N1). Evidence: the golden file and its sha256, plus the MG-1129 test log. |
| T17 scoped regeneration | "Verify direct and caller transaction, ID allocator, overlap, boundary, actual seed/strategy and exact undo." | **Accept.** No experimental success is claimed. The scoped study stays separate (MG-1109). | Verify planted region edits: untouched bars byte-identical through the independent reader, a planted crossing note caught, undo restoring the exact revision hash, the actual seed and strategy logged. |
| T18 locks | "Test mutation entry points and export transformations, not prompt instruction." | **Accept.** Export transformations (overlap resolution, clamping) are added, because they can change a locked note after the edit check. | Goldens G01-G21 on the oracle and the product. Research checks the lead's list of mutation entry points (GUI, CLI, MCP, MGL apply, scoped regeneration, export) for completeness and verifies a planted locked-note change on each one. |
| T19 structure | "Counter universal 'same-label sections more similar than different' rule." | **Accept the counter.** Our requirement was a universal rule. A varied chorus, a contrasting bridge or shared backing can break it legitimately. It becomes an advisory recurrence audit from actual notes; a failure only under a hard brief rule; `undefined` when it does not apply. The owner is the lead's choice. | Define the optional form audit: measure, role/time alignment and a predeclared threshold. Fixtures: repeated hook (recurs), varied chorus and contrasting bridge (advisory, not a failure), fewer than 2 same-label sections (undefined). |
| T20 motif | "Recurrence does not prove development or originality." | **Accept.** | Provide original transformation fixtures (transposition, rhythmic augmentation, offset) and negative controls with explicit matching tolerances. Verify recurrence is detected from reimported notes with motif metadata stripped, and that the MG-287 inflation case is flagged. |
| T21 album | "No claims of album coherence; separate new exploratory protocol if ever activated." | **Accept.** Research writes the E31 v2 design (b63 P1-P3) as a new protocol. It is not activated. | Verify that `auto log <album run id>` returns the record on a planted run, that an empty set gives null (never 0), and that readiness refuses arms equal by construction. Every arm must be reachable and distinct on planted data. |
| T22 groove | "Only declared kick/bass relation, not universal groove optimum ... intentional syncopation control." | **Accept.** | Predeclare the alignment threshold and an intentional-syncopation fixture (must not be flagged). Verify alignment after groove and humanize on the planted pop slice, and byte-identity without the guide. |
| T23 export loss | "Refuse locked-note loss unless authorised; no PL-05 false mapping." | **Accept.** The PL-05 link was already removed (crosswalk §3, lead correction, V). Event loss, omitted metadata and unsupported events are counted apart. | For a planted song with each lossy element, compute the expected loss counts independently and compare them with the export report through MG-861. Verify a locked-note loss is refused without the authorising flag. |
| T24 DAW | "Missing input skip/not_run and required host criterion remains unmet." | **Accept, and widen it.** The fix is allocated as MG-1142 (b81 §3). `governance.daw_ableton_reports` has the same vacuous pass (V: b81 §3.3, daw_reports.cpp:772-777, :690). Fold it into MG-1142 or give it its own id (the lead decides). `export_not_host` is accepted. No tested-Live claim. | Verify b81 D1-D5, including CTest showing **Not Run** (exit 77) on a checkout with no evidence folder, and that the gate summary and mg_ledger evidence lists count it as not_run. Confirm no research file cites either check as evidence (R: §70 T24 line). |
| T25 reproduction | "'Independent-host same-commit' is not a synonym for WSL." | **Accept.** Our label set let WSL fall under "independent-host". Revised labels (I): `same_host_recompute` (W), `same_host_os_toolchain_change` (WSL), `independent_host` (macOS, only when a separate machine is verified), `patched`, `not_run`. No audio equality. | Write the protocol and read the receipts. Verify on a planted ladder that every label is assigned exactly, that not_run is never "reproduced" and patched is never "same-commit", and that binary, OS, toolchain (ucrtbase version) and tolerances are recorded. |
| T26 provenance | "Hashing a path after replacement is not proof of executed bytes." | **Accept.** The hash is taken of the executing image at launch, or through a verified immutable launch binding. | Verify a planted swap test (the binary is replaced after launch: a mismatch is detected and the run refuses or flags it), unique attempt folders with attempt-1 bytes unchanged, and the driver refusing on a sha256 mismatch. Fill and check the pin table at the study freeze. |

Count (V, this table): 26 rows. Accept: 23. Accept with an owner-mapping counter: 2 (T02 -> MG-1141; T07 MG-1133 = FS-B).
Accept and widen: 1 (T24, `daw_ableton_reports`). Accept as a correction to research's own wording: 6 (T01, T10, T12,
T13, T14, T19), all included in the 23. No R5 correction is rejected.

---

## Part 10. Listening

### 10.1 MG-1140 status and dependencies

| Fact | Label |
|---|---|
| MG-1140 is the listening-packet id: `studio listen packet`/`unblind`, `mg_evidence listening-check`, BS.1770-5, to b5 Revision 3. | V (b74 M1; b80 A14 and E5) and R (§67) |
| Its dependencies are MG-1045 (round8/integ-next; it builds a MIDI-only packet and does not meet b5 Rev 3) and the existing render path, MG-294 (FluidSynth) and MG-284 (oscillator). **Not MG-1102**, which is the lock and edit-cost oracle. | R (§67 and the §67 correction) |
| Its specs are paused after plan on `round8/specs-mg1140` e0248fbd3 under the owner's token cap. No tool exists on main or on round8 today. | R (§67 correction); V (b64 §1 item 4, "none of the three exists on main") |
| Acceptance: draw_codes.py reproduces the key and `mapping_sha256` on planted pairs; BS.1770-5 matches the reference values within 0.1 LU; MG-284 output stays byte-identical with the `blind_listening` fade-in option. | R (§67); V (b70 part 5 §7.3) |
| A hash-pinned round8 build is accepted for LP1, with these conditions: binaries copied out with a bin-manifest sha256; the id's own tests pass; the manifest names branch, commit and manifest sha256; the label "exploratory listening; round8 build, not main". | R (§67) |
| b64 steps 1-6 may run now. Steps 7-9 and 13 wait for MG-1140. There is no stopgap: a second renderer would break the single-render rule. | R (§66 G1) |
| Stale text still to fix: b70 part 5 §7.3 says "PB-35 (b22)"; b80 A14 says "MG-1045 + MG-1102". Both should read "MG-1140 (formerly PB-35), on MG-1045 and the MG-294/MG-284 render path". | V (b74 M1 lists b70 lines 33, 1101 and 1181; b80 A14 line 61 is an extra stale reference found here) |
| No session date and no eligible pair count can be stated. | U |

R5 §7 agrees with this (V: R5 table row 531a64398 and §7). Research agrees with R5 that RC1 closeout does not depend on
the LP1 session. LP1 is recorded as `pending` (tool not built) or `not held`, and kept distinct from the record (I).

**For the 400 USD appendix (I):** the study's listening protocol must pin the MG-1140 build it uses (commit and
bin-manifest sha256), and the tool must take the study's arm labels (T, P+) as configuration rather than b5's F/O.
Research verifies the planted-pair key reproduction again on that pinned build before the study draw.

### 10.2 R5's appendix eligibility text: accept, with three qualifications

R5 §7 accepts the appendix if: both songs are Q-qualified; at most 20 seeded pairs, one per brief; new draw and order
seeds; 45 s excerpts with stated padding and fades; the same lawful renderer; RMS matching with a peak bound and the
BS.1770 check; counts only; no abstract claim; no volunteer O07. It adds two clarifications: publish eligibility and
selection counts per arm and pair, with part B counted separately; and flag short padded excerpts, the actual section
and possible instrumentation cues without revealing them during ratings.

Research **accepts** all of this. It matches b70 part 5 §7.2 row for row (V), and the two clarifications close a
survivorship gap that §7.2 left implicit. Three qualifications:

1. **Timing (counter: needed for outcome-blindness).** The pair-level eligibility counts (both qualified, T only, P+
   only, neither) are the four paired cells of the primary. Publishing them, or even drawing the pairs, reveals the
   primary. So the draw runs only after the primary analysis is recorded under its fixed rules, as b64 precondition 3
   already requires for lane O (V). The appendix's eligibility table must equal the primary's four cells exactly; a
   mismatch is a defect, not a second tally (I).
2. **Cue flags are mechanical (counter on method).** The operator never opens a WAV or the key (V: b64 §2), so the flags
   cannot come from listening. The tool computes them from the SMF and the render log: `pad_seconds`, section at the
   excerpt start, track count, the program-change set per side, silent seconds. They are written to the key side and
   shown only after the sheet is locked (I).
3. **Padding will be common at F16 (I, arithmetic).** A 32-bar 4/4 song at 120 bpm lasts 64 s. From the first bar line
   at or after 30% (19.2 s), 44.8 s remain, so the 45 s excerpt is padded by about 0.2 s. At 140 bpm the song lasts
   54.9 s and the pad is about 6.6 s. Q4 requires one tempo event equal to the brief tempo (V: b70 part 4 Q4). Both
   songs of a qualified pair share the brief, so their lengths and pads match. The pad is therefore no cue *within* a
   pair, but excerpts lose the song's end. The appendix states this, and `pad_seconds` is reported per item.

**Proposed eligibility wording (I):**

> Part A draws at most 20 pairs from the T vs P+ primary contrast, one per brief, by a seeded draw with new draw and
> order seeds fixed in the listening protocol before any study song exists. A pair is eligible only when both songs
> pass the study's qualification endpoint (Q1-Q10, and Q11 if adopted). The draw runs only after the primary
> analysis is recorded. The report gives, per arm and per pair: songs started, songs qualified, pairs eligible (equal to
> the primary's both-qualified cell), pairs drawn, pairs listened and pairs missing. Part B draws at most 10 excerpts
> from all study songs, qualified or not, with the part-A songs left out, and is counted separately per arm, including
> `part_b_stopped_after`. If fewer than 20 pairs are eligible, all are used. No pair or song is replaced, removed or
> redrawn after rating starts, and none is chosen by hand.

### 10.3 R5's masking text: accept, with proposed wording

R5 asks for flags on short padded excerpts, the actual section and possible instrumentation cues, hidden during
ratings. b70 part 5 §7.2 already states the length/instrumentation and non-naive-listener limits (V). Research
**accepts** R5's addition and merges the two.

**Proposed masking wording (I):**

> Masking limits. Arms can differ in instrumentation, density or texture. Those differences can reveal the arm, or
> they can be real musical effects of the treatment; the appendix cannot tell the two apart. The four-role F16
> template, equal brief tempo within a pair and equal 45 s excerpts reduce length and timbre cues but do not remove
> them. Each item records, from the SMF and the render log and not by ear: `pad_seconds`, the section where the excerpt
> starts, track count, program-change set and silent seconds. These are kept with the answer key, are not shown during
> ratings, and are reported with the counts after unblinding. Excerpts cover at most 45 s of a 32-bar song, and padded
> excerpts end in silence. The single listener is the system's owner, who knows which arms exist, so the listener is
> neither naive nor independent. No source read tests where an excerpt should start or whether 45 s represents a song
> (b25, Gaps). Results are one listener's counts, not a quality estimate or a population preference.

Kept unchanged (V: b70 part 5 §7.1-§7.2; R5 §7): owner only, no participant study, O07 removed by forward amendment,
counts only (no test, no p value, no interval, no sign test), outside every primary and secondary outcome and never in
the abstract, a hard stop at 60:00 with part B cut first (R: §66 G6), FluidSynth with FluidR3_GM for the whole packet,
and the oscillator fallback only by a dated ruling covering a whole packet.
