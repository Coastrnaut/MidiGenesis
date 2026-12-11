# Non-writer check of `rc1-methods-draft.md` (outcome blind)

Checker: research doc-only reviewer, not the draft's writer, 2026-12-11 (EST). Subject: `docs/lab/paper/v2/rc1-methods-draft.md`
as committed at 28ab7a9d3 (317 lines). Line numbers below are that file's.

What I did not open: `rulings-2026-12-10.md`; anything under `docs/lab/research-review-audit/steer13/` (so not
`s2-midi-lane.md`, the file the writer saw); any cells file, result.json, run folder, lane log, room.log, `t1-report.md`,
MidiGenesis-out; any held-out path; git log subjects. No build, binary, token or send; 0 USD. I opened every committed
file the draft cites, except the RP-213..RP-222 files (I checked only that they exist).

## Verdict: FAIL, fixable by wording and citation edits only

No number, interval, direction of effect or "as expected" wording from any result was found (check 2 has no leak of
results). The draft fails check 1 (four wrong or missing sources), check 4 (the build table states P1's build as
"designed" when the design left it open), and has three past-tense sentences that state run facts (check 2, process
facts, not results). Checks 3 and 5 pass. After the fixes below the draft can pass without a re-read of any result.

## Check 1: statements against their cited files

| Line | Problem | Fix |
|---|---|---|
| 30-32 | Says each of the frozen ring, MIDI lane, O, P1, P2 and P5 was "fixed before its first send". The cited files do not show that: `surplus-options/README.md` covers P1-P4 only, and its rule is that each protocol is to be fixed before its first send. `p1-midi-production.md` is headed "draft protocol; not frozen until the owner approves the cap". The closeouts "Protocols" table lists O and P5 as "lead to confirm". The MIDI lane's protocol (`midi-lane-studies-protocol.md`) is not cited. | Replace with: "Each line was to run under its own protocol, fixed before its first send, with its own cap, order and label (README rule). The O and P5 protocols are lead-owned; their shas are 'lead to confirm' in the closeouts Protocols table. The P1 protocol file is headed as a draft until the owner approves the cap." Add `midi-lane-studies-protocol.md` (header) to the citation. |
| 35 | `specs/rp-207-.../spec.md` is cited for "results are read only after T6", but that spec does not mention T6. Its fill rule is the lead's ENDED reference. | Drop the RP-207 citation here, or cite `lanes/exploratory-closeouts-deviation-001.md` L-3 (analysis files named before T6). |
| 55-56 | Cites `rp031-protocol.md` "section 4" for the pinned model with no fallback. That rule is in section 2 ("Build, route and model"). | Change "section 4" to "section 2". |
| 66-68 | Says only "RP-031, T1, T2" were designed under the earlier automatic key-switching rule. The T1b protocol (section 4) and the RR protocol (section 2) also name the automatic key-switch rule. | Write "RP-031, T1, T2, T1b and RR"; add "for the frozen ring the per-lane rule above then applied" with `CLAUDE.md` "Paid key switching". |
| 181-182 | P2 "Purpose: more O vs O-min pairs", cited to `surplus-options/p2-o-extension.md`. That file says "more F vs O pairs". The O vs O-min design and "no F arm" come from the closeouts section 5 (copying rulings §99a) and from `p2-check-key5-release.md` A3 (protocol O's commands). | Cite `lanes/exploratory-closeouts.md` section 5 and `lanes/p2-check-key5-release.md` A1-A3 for the arms. Add: "The earlier draft `p2-o-extension.md` said 'F vs O'; the closeouts section 5 forbids that wording (no F arm in P2)." |
| 196-197 | P1 key: the draft says "Key 4 only". `p1-midi-production.md` says "on keys 3 and 4 (then key 5 under §84)". | Keep "Key 4 only", but cite the per-lane amendment (`CLAUDE.md`, "Paid key switching", 2026-12-10 14:58 EST) and note that it replaced the protocol's keys 3 and 4. |
| 222 | Cites note 002 section 1.7 for "classes 3-7 are never imputed, replaced or pooled". That section is about class 2 and "the stated fix"; the rule is in note 001 section 1.2. | Cite "(note 001, section 1.2)" only, or add 1.7 just for the class 2 wording. |
| 74-75 | The "Question" sentence is the writer's own wording; `paid-supplement-draft.md` section 2 has no question sentence. | Add "(paraphrase of the arms and primary outcome in section 2)". |

Everything else I traced matches its source: the build shas and the 46-file manifest, T1 and T2 designs and amendments
A1-A8, T1b lines, decision rules and B2, RR-1..RR-5 and C2's seed labels 31 and 32, P3, lane O's arms, order file and
cap-priority rule, P5's 5.00 sub-cap and its MG-1101 probe, the 300 to 305 cap change, P2's 75 pairs and 90.00 line,
the key-5 release facts, the seven row classes, balance line, rounding, five settings, "reached the model", lead-fact
rule, the single O + P2 pooled row, the funds rules and the $2 floor, the T2b/T4b disclosure, the closeout field lists
and forbidden wording, and limitations 1-9 against `rp031-report.md` section 9.

## Check 2: wording that could come from results

No outcome, interval, direction of effect, count of rows actually run, money actually spent or "as expected" wording
was found. Section 0 names the kinds of figures the writer saw but states none of them. These sentences state run
facts in the past tense; they are process facts, not results, but a Methods text written as designed should not
assert them:

| Line | Sentence | Fix |
|---|---|---|
| 96 | "Stage 2 ran under `--cap 499.00`" | "Stage 2's registered cap is `--cap 499.00` (ruling R5)". |
| 313 | "Lane O shared the machine with frozen-ring lines" | "Lane O was designed to run beside the frozen-ring lines (o-plan section 4); contention is a disclosed limit." |
| 315 | "O, P1, P2, P5 and T2 ran on unfrozen builds" | "O, P2, P5 and T2 were designed for unfrozen builds; P1's protocol allowed either build (see section 2). T2 runs only if the optimised build was GO by Thu 2026-12-10 20:00 EST (midi protocol section 4)." |
| 198-199 | P1 "has two segments, P1-a and P1-b, which differ in max_tokens" | This is a change made during the line, not a design. Keep it but move it out of "as designed": "The P1 field list, fixed during the line, records two segments, P1-a and P1-b, that differ in max_tokens." |
| 44 | "re-hashed 46 of 46 before each line" | Reads like a result. Write "to be re-hashed (all 46 files) before each line". |

## Check 3: the "exploratory, not evidence" label

Pass. It is in the title, the bold label at line 3, the shared label rule (lines 209-210), T1/T2 (line 148), O-min
(line 160), P1 (line 194) and limitation 1. Optional: add "(exploratory, not evidence)" to each 4.x heading so a
section quoted alone keeps it.

## Check 4: build per lane

Pass for every lane except P1:
- Frozen 3190b5597: RP-031 stage 2 and supplement, T1, T1b, RR-1..RR-5, P3, lane O's F arm (M3 as recorded) and the
  frozen-build MIDI batches. Supported by `rp031-report.md` section 2, `midi-lane-studies-protocol.md` section 2,
  `t1b-protocol.md` section 2, `rr-replication-protocol.md` section 2, `o-plan.md` section 1.
- Reserve 8555d5e46: T2 (A7). Also missing from the table: `midi-lane-studies-protocol.md` section 4 puts the rest of
  the optimised-build half of the production batches on role tokens 1500 and turns k*. Only the reserve build has those
  options, but no file names that half's build sha. Add a line: "optimised-half production batches: build not named in
  the committed protocol".
- Optimised 65bcd68d7: O, O-min, P2 (protocol O's commands), P5. Supported.
- **P1.** What the committed files support: `surplus-options/p1-midi-production.md` says the build is "the frozen
  3190b5597 bin-root copy, or the optimised v2 65bcd68d7. The owner picks one". The README gives P1's time as "on the
  frozen ring". `lanes/p1-scale-reference-fields.md`, written later during the line, fixes the label "optimised build
  65bcd68d7 + p1-stream patch" for every cited P1 number, and its field 1 takes each segment's build from the lead's run
  record. No committed file I read records the owner's pick, defines the "p1-stream patch" or gives the patched
  binary's sha256. So the table row at line 47, under "Used by (as designed)", overstates the design.
  Fix line 47 to: "| frozen 3190b5597 or optimised 65bcd68d7 (owner's pick) | P1 | `p1-midi-production.md` |". Then add
  under the table: "The P1 field list, fixed during the line, labels every P1 number 'optimised build 65bcd68d7 +
  p1-stream patch'. No committed file read here defines the patch or gives its binary sha256. The build of each segment
  is field 1, taken from the lead's run record." Lines 51-53 already say most of this; keep them.

## Check 5: plain English

Pass. No regex anywhere, and no command a reader must run. Short forms (ITT, HL, MDE, W, S, C) are used in sections 4.1
and 6. Spell out ITT ("intention to treat") at its first use on line 90. S, C and W are defined at line 242.
