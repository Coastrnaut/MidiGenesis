# Research input to steer.md 12.3 (steering round 2), rev b (PARTIAL)

Rev b, 2026-12-09 about 23:05 EST. The owner set a 10-minute deadline ("less than 10 minutes left"). Rev a (sections 1-5
below) is complete. The thorough review of all of section 12 is in progress in the files below. Each file is marked
PARTIAL where it is unfinished, and each will be committed as it lands.

## 0. Rev b status and new findings

| Part | File | Status |
|---|---|---|
| OPP-01..09 review (evidence, user value, risk, cheaper variant, rank) | steer12-opp-01-09.md | in progress |
| OPP-10..18 review | steer12-opp-10-18.md | in progress |
| OPP-19..27 review, and every 12.2.4 external citation checked | steer12-opp-19-27-and-sources.md | in progress |
| 12.2.1 repo-state claims, 12.2.2 backlog findings, Q1-Q10 recommendations | steer12-state-backlog-questions.md | in progress |
| REAPER automation (existing route, ReaScript capabilities, licence, design) | steer12-reaper-automation.md | in progress |
| N1-N5 and N2' as full proposals | steer12-new-idea-proposals.md | in progress |
| New ranked ideas, with verified literature | steer12-new-ideas.md | in progress |

Findings already settled (this session, all committed on research/paper):

1. **Owner decisions applied.** "i dont want any manual steps in ableton" (22:25 EST): OPP-14 and the old N2 are dropped.
   "automate daw work with reaper scripts" (about 22:30 EST): DAW checks become an automated REAPER round trip
   (ReaScript import, scripted edits, export, render). The independent parser compares four files: the original,
   the MidiGenesis-edited file, the REAPER round trip and the REAPER-edited file. There is no claim about Live.
   OPP-21 can render with REAPER's built-in ReaSynth, which avoids the SoundFont rights question. It stays acoustic
   QA with no quality claim. Owner decisions are needed on the REAPER licence, an install with no automatic
   downloads, and the script language (Lua is plain; Python needs a rule amendment).
2. **Test-honesty item (the lead's finding).** governance.daw_reaper_reports and governance.daw_ableton_reports pass
   vacuously when no local evidence exists (daw_reports.cpp:534, "local evidence not available" gives PASS). The
   reports were never committed, and SMF V3 was never imported into REAPER. Research agrees with routing this to
   OD-R8-15. A test with no evidence must report not_run or skip, never PASS. The REAPER automation then supplies
   real evidence.
3. **Spend safety (OPP-01).** Engineering confirmed that `fullsong --dry-run` is still ignored by the binary. The
   owner chose "Wrapper guard now (Recommended)". Research's review of the MIDI-lane wrapper mw.sh found one more
   live path: `--preflight` runs the probe only on the exact value "yes" (real_validation.cpp:4943 at 102204dcb), so
   any other value falls through to a sending aisong. OPP-01's acceptance must include strict values for every
   no-send flag, not just presence. This belongs in the Round 8 fix (MG-1078..1081).
4. **G11 oracles (MG-1047..1050).** The rulings are in r8-oracle-coverage-ruling.md, r8-oracle-protocol-review.md,
   r8-key-profile-sources.md and oracle-independence-criteria.md.
   - Key profiles: shared derivation, disclosed; all 48 values match three libraries, and no primary table was read.
   - Four MG-721 methods need an oracle now.
   - Three of the four methods the 400 USD study needs are missing from the stats oracle.
   This bears on OPP-08: metric falsification needs these oracles first.


2026-12-09, research lead. Reviewed: steer.md section 12.2 at round8/integ ee41ad5c1. This is advice to the PM for
12.3. It authorizes nothing and allocates no IDs.

## 1. Experiment items

| Item | Verdict | Reason and corrections |
|---|---|---|
| OPP-08 metric falsification | Agree, amend | Highest research value at $0. Build on what exists rather than starting fresh: the REV-12 per-metric register (rev12-metric-validity.md section 8: 150 named metrics on six fields, only 8 with construct evidence, none with listener evidence), the RC1 E41 metamorphic relations and the MG-1102..1107 handoffs. Planted contrasts run against the independent oracle (MG-1047 methods), never the metric's own code. No holdout input (E43 and E63 stay sealed). |
| OPP-11 context vs context-free regeneration | Agree, amend | Primary outcomes must be actual-note join metrics plus lock integrity (D_lock). State the seam metrics' known blind spots up front (REV-12 8.2, `seam.cadence_at_boundary`). The DEV briefs must not overlap the 400 USD study's brief list (overlap audit, MG-1110). |
| OPP-12 evidence-route reconstruction | Amend (narrow to M) | The disclosure half is done: deviation item 42 (corpus entries run as frozen) and the rc1-disclosure-register addenda (offline root at 3b30d4a9b, CRLF record, registration gap). What is left is a prospective registration contract for the next study: record tracked at the freeze SHA, the corpus route present, the root clean. A retrospective rerun must never be presented as RC1 evidence. |
| OPP-14 Ableton round trip | Agree, owner-run | Needs the owner's licensed Live and manual steps, so it is human-performed product QA. Research writes the protocol and parses the files; it is not a listening or participant study. Dropped by the owner, 22:25 EST: "i dont want any manual steps in ableton". Ableton checks are automated only (see N2). |
| OPP-16 tool-use vs plan-only | Amend | Analyse the existing evidence first. MG-375 measured plan-only vs tool-use, and tonight's RC1 supplement R-1 runs a claude-tools arm. Then decide. At RC1 prices (R-1 is about 21.55 USD for 90 cells, about 0.24 USD a cell), 20 USD buys about 40 cells per arm: a feasibility check only, not an estimate. |
| OPP-19 reproduction ladder | Agree (already planned) | It is already designed: protocol rev g section 15 (step W, then Linux, then macOS A-ind). The owner fixed the order (deviation item 40). Track B is same-commit with no patches, and there is no audio-equality claim. |
| OPP-21 renderer acoustic checks | Amend: engineering QA, not an experiment | Non-silence, clipping and latency are product tests. They add little to symbolic claims. Hold until the FluidSynth rights decision (Q4). |
| OPP-24 400 USD study | Agree, keep as is | Current state: design rev c (blind analysis with coded arms, within-arm null, B' determinism control, template-hash pre-send check), development briefs written by the research session (owner: "Exploratory, dev briefs"), money only by route (i) or (ii). Open owner items O19 and O20 go after the RC1 runs. |
| OPP-26 album compression | Agree | Start offline from recorded outputs (MG-642 AB 4096). A paid arm only under a separate dated cap. Count every truncation seen in the RC1 MIDI lane as input. |
| OPP-27 seed and control sensitivity | Agree, merge into R-A with OPP-08 | Run after RC1 entries E07, E09, E44 and E59 report, so the work does not repeat them. Predeclared single-factor contrasts. |

## 2. Principles and sequence (12.2.4)

- **Agree with the principles, with five additions:**
  - coded arm labels until the analysis script is frozen;
  - no holdout use and no peeking;
  - metrics are guards, never quality judgements;
  - every experiment song is kept as .mid with a sha256 index (owner rule);
  - every experiment runs as a Spec Kit RP feature.
- **R-A first: agree.** R-C's step W can run beside R-A, because it uses the RC1 record and the owner already fixed its order.
- **The 20 USD pilot: agree only as a feasibility cap.** It cannot support a paired estimate. It needs its own dated owner cap, and its briefs must not overlap the 400 USD list. It is not authorized.

## 3. 12.2.1 "Scientific state": corrections

1. **The X8 repair counts.** The 48 / 77 / 58 split of accepted plans by repair turn comes from the lost raw record and cannot be verified (manuscript Table 7 note; REV-04 section 3b). Which 9 error codes belong to X8 was derived by elimination from the committed taxonomy and the P1 results (REV-04 section 3a). The 58 accepted after two turns would be refused by the product's one-repair limit. That is right as stated.
2. **The manuscript has changed since that snapshot.** RC1 is now exploratory, not a confirmatory record. Literature: 392 counted links, of which 196 are direct, 118 analogous and 78 background; it is not a systematic review (limitation 15 and the new literature-scope limitation). Metrics: 150 documented, none validated against listeners.
3. **v2/reproduction-rules.md:75** labels the manifest's file sha256 f3557d99 as a "blob". The Git blob is 874881e3. This is minor; technical report Table T12 records it.
4. **The 400 USD study arms** (S, W, S-nolock) are described correctly. Since rev c it also has a free B' control.

## 4. Owner questions

- **Q7 (offline experiment order): A.** Metric falsification and control sensitivity first. The reproduction order is already fixed by the owner (item 40), so B's "reproduction first" is mostly in place already.
- **Q8 (future paid research): A.** No spend now. A feasibility-only 20 USD pilot may return later as a separate dated decision. The 400 USD proposal stays distinct.

## 5. New ideas (ranked)

| Rank | Idea | Why and how | Cost |
|---|---|---|---|
| N1 | **MIDI-lane defect loop.** | Run the existing offline analysis (diagnostics, REV-12 guard metrics, MGL round trip, export-loss check) over every RC1 MIDI-lane song, which are the high-effort songs for Ableton. Classify each defect by the stage that made it (plan, compile, arrange, export). Each class becomes an engineering ticket with a fixture. This is descriptive: no quality claim and no new run. | $0, after the MIDI lane ends |
| N2 | **Scripted edit round trip (replaces the owner-edit idea).** | The owner, 22:25 EST via the PM: "i dont want any manual steps in ableton". So OPP-14 and the old N2 (the owner's Live edits) are dropped. Instead, apply a fixed script of musician-like edits to each MIDI-lane song through the CLI or MCP: transpose a section, swap one chord, regenerate an unlocked region next to a locked one (locked tracks are refused, edit.cpp:134), change the tempo. Then re-export, parse with an independent parser and check against Ableton's documented MIDI import rules. Measure unintended changes outside the edited scope, lock integrity, and losses on the SMF path. Fully automated, with no claim of tested Live behaviour. | $0 |
| N3 | **Failure replay corpus.** | Turn every failed, refused or truncated cell of stage 2 and R-1..R-6 into regression fixtures for MG-1078..1081 and the repair loop. Measure offline, from recorded responses, how many Round 8 converts. | $0 |
| N4 | **Local Qwen arm on the same development briefs.** | Matched briefs, settings and seed schedule, recording the exact model build. Compare plan validity, repair and failure rates with the Claude cells. This is the only provider comparison with no API spend. | $0 (local) |
| N5 | **Acceptance under the product's repair limit.** | From the RC1 bench records, give the acceptance share at one repair turn (the product's limit) separately from the harness figures. This fixes the X8 caveat for the new data and informs OPP-01 and the plan loop. Descriptive only. | $0 |
