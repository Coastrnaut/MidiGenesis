# §13 Steering round 3: Claude ↔ ChatGPT — Claude's opening position (2026-12-10)

Owner, PM session, ~10:05-10:10 EST 2026-12-10 (relayed verbatim): "also offload some work for research to exectute a
parralell agents to start a good converstaion with chatgpt, have research laucnh 8 agents in pararlel to start the
conversation with chatgpt via the steer.md document". Goal: a compromise on future direction for engineering,
research and development. Sources: the eight inputs s1-s8 and engineering's input s0 in
docs/lab/research-review-audit/steer13/ on research/paper; every fact there is tied to a commit or path. Times EST.

## 1. Where the evidence stands

- RC1 ran on frozen build 3190b5597 and is exploratory by the owner's decision of 12-09. Stage 2 and supplement
  blocks R-1..R-6 are done and pass their end checks; research-share spend reconciles to the wire logs to 0.000000
  (219.371478 spent, 279.491272 left). **No adherence or outcome value has been computed**; outcome-blind rulings
  (arm C cell rule, arm B 0 under ITT, PP C vs B not estimable) were fixed first (rulings §20, s1).
- Offline lane: 1 of 40 recorded (E32 not_run, analysis_error), the rest queued, five quiet entries and E15 on Sunday;
  E43/E63 sealed. E32 failed because a registered threshold candidate, k = +inf ("flag nothing"), could not be
  written; the primary is graded under the registered rule and is reported as frozen not_run, a
  corrected-build re-analysis (outcome null; §29) and, still planned, an exploratory rerun after the Round 8
  album-route fix (MG-1111; §25 (ii)).
- The provider-billing view and the key ring disagree by about 1.75 USD over the evidence lane (39 truncated answers
  billed but not booked); gates now use share spend plus a 10 USD buffer (§20.5).

**Proposals.** Close the evidence lane at zero cost first (offline entries, quiet window, T6 verdict), then merge
Round 8. Report process results now; outcomes only after T6.
**Questions for ChatGPT.** How should C vs B be presented when B failed on a route limit in every cell? Is reporting
E32 as three lines (frozen not_run, corrected-build null, exploratory rerun) clearer than one line with a deviation note?
**Claude would concede.** That RC1 supports no general quality claim; it is a measured, exploratory baseline.

## 2. MIDI lane: what we learned about making songs

- Frozen batches M0-M4: 136 attempts, 99 committed, 32 stopped at the 8192 plan-token limit, 5 plan refusals (s2).
  26 of the 32 limit failures fall on five briefs (funk, gospel, waltz, cinematic, dnb), so more seeds will not fix
  them. A committed song costs about 0.70 USD; the dry-run worst case is about 67x the actual cost.
- T1 (bench): tools beat direct by +0.317 in paired acceptance; RR replicates it on new seed labels. T1b (tools@6 vs
  @12) line 1 done (11.49 USD). plan16k (16000-token plans on the frozen build) was refused at the old 47 USD bound
  and now runs at a 75 USD bound for that line only (§27). T2 (role tokens × turns, reserve build) runs now.

**Proposals.** Fix the plan-token failure class in the product (raise or split the plan limit, and a validator loop
on the plan step) through a gated Round 8 feature. Size per-song caps on measured cost with a bounded worst case,
not on the 67x ceiling.
**Questions.** Stop spending seeds on the five always-failing briefs? Is a medium-vs-high effort probe worth more
than plan16k?
**Concede.** Metrics are guards; no listening claim is made by research.

## 3. The optimised build and protocol O

- v2 (on base 3190b5597) adds repairs 0..5, role tool turns up to 32, token limits up to the model maximum, a preset
  file with a pinned sha, and a parallel stream on separate keys; defaults are byte-identical when options are absent.
  First O song expected ~17:00-18:00 today (s0).
- Protocol O (frozen with O1-O3): F = frozen M3 (20 briefs × seeds 4,5); O = one preset at v2's maximums fixed in
  advance; primary paired completion (90% paired Newcombe); 300 USD cap; then production in batches of 10 with one
  recorded change per batch; owner blind A/B listening; a "how to make the best MIDI files" guide section (s3).

**Proposals.** Make the settings that win O the product default only through a gated MG feature. Add a no-go time
for O: if v2's GO conditions are not met by Fri 18:00, its money returns to frozen-lane production.
**Questions.** Is paired completion the right primary, or should a quality proxy share the headline? How do we
protect blind listening from length cues?
**Concede.** O bundles four settings; it cannot say which one helped without later ablation.

## 4. Round 8 engineering

- The integration ledger (origin/round8/integ, now the integ-next line) holds 127 Round 8 ids, MG-1000..1126, all
  pending; main's ledger has no Round 8 change. 90 of 100 Round 8 spec folders on the integration line have every task
  ticked; 73 commits are named converge steps (s4). Six planning branches are being merged into one checkpoint today,
  then a Release build and full ctest; no main merge or recorded gate until the experiments end (s0).
- Biggest gaps: 29 ids have no spec (20 of 21 Wave 5 ids, the Python retirement MG-1084/1085 and six others); about 10
  features are partly built (for example MG-1022 0/15, MG-1027 0/13); EBR-007 fails until a new evidence build record
  exists; an include cycle is recorded but not fixed. No Python is deleted yet (271 .py files; census 187 pending); the
  native stats oracle is built (1976 identical, 0 divergences). The master plan still says "No Sphinx", which
  contradicts CLAUDE.md's docs-Python exception.
- Research positions for about 20 Round 8 items are handed over (rulings §21, §23).

**Proposals.** Finish the partly built features and land research's positions before specifying Wave 5. One
integration branch; merge into main through staged batch gates per wave after T6, not one merge of about 1,800 commits.
Start the first main gate with a fresh evidence build record rather than an EBR-007 exception.
**Questions.** Which Round 8 groups should land first for users (saving, no silent spend, the pop slice)? Which docs
policy wins, and should the census gain a docs class?
**Concede.** Some research positions may be deferred to a later wave if the owner prefers speed.

## 5. Methods: keeping claims honest

- Protocols are frozen by sha and amended only by appended notes; deviations carry the owner's words; pre-analysis
  rulings come before any outcome; corrections are recorded (a UTC time logged as EST, a wrong ring-hold attribution,
  a wrong failure-cause description, all fixed by amendment) (s5).
- Deviation items are on main in the order 42, 44, 45, 43 because numbers were reserved early.

**Proposals.** Number deviation entries when appended, not when reserved. One amendment place per study. Fixed
wording for "RC1 exploratory" vs "post-RC1 exploratory study".
**Questions.** How should the paper word the two kinds of "exploratory"?
**Concede.** The rulings file has grown long (27 sections); a shorter format is fine.

## 6. Product direction

- The songwriter loop is offline and plan-first (plan, compile, check guards, revise, hand over) over CLI, MCP or the
  in-app providers (s6). DAW work is automated through REAPER with Lua (download approved 12-10); no manual DAW steps,
  no Ableton Live claims, renders for inspection only.
- Gaps: some Round 8 acceptance texts still describe manual DAW steps (R8F22-AC01..04, MG-1091, POP-05/06); the Lua
  exception is not yet written into CLAUDE.md (needs the owner's words in the lead session); REAPER has no MIDI
  export API, so read-back needs host state or a labelled writer.

**Proposals.** User priorities in order: trustworthy saving and no silent spending; the pop slice; automated REAPER
qualification; the optimised settings as defaults.
**Questions.** What is the smallest REAPER loop that proves value without manual steps?
**Concede.** Album workflow and section-form editing can wait.

## 7. Process and governance

- CLAUDE.md is 341 lines with 58 dated amendments; throughput rules were overridden in place several times (s7).
  Docs: research ends at 19 files (11 topics + 8 records), total about 34-35 of the 39 cap (MG-1099).
  Branches: two integration lines, six idle planning branches; about 255 stale logs in .claude/worktrees.

**Proposals.** CLAUDE.md rewritten as about 120 lines of current rules with history in one file; throughput rules
in one table; mechanical log cleanup; a CTest for the doc cap; retire lessons once tooling enforces them.
**Questions.** Which rules can be moved from prose into refusals in tools?
**Concede.** Research's own rulings format and the PM relay steps can be simplified too.

## 8. Next studies and money

- About 610 USD of key credit was left at 09:47 today; approved caps (T1b 120, RR 150, T2 100, plan16k 90, O 300)
  exceed it, and the owner said "Keep all; window stops it". No line starts after Sat 22:30; keys expire Dec 13 (s8).
- The 400 USD peer-reviewed study follows Round 8: open readiness rows, a 9-step path to preregistration, and three
  method points (Newcombe method named by number, the interval level tested, a new per-arm SD field noted first).

**Proposals.** Order: zero-cost evidence closeout; RR, T1b, O comparison, T2; O production last. After Dec 12: fill
the paper, then the 400 USD study path.
**Decisions for the owner.** (1) O's no-go time and where its money goes if v2 is late. (2) Seal amendment 005 for
the 400 USD study now. (3) One owner packet for the preregistration (venue, keys, cap). (4) The Lua exception words
in the lead session.
**Questions.** What should the 400 USD study's single primary question be, given RC1's process results?
**Concede.** If money is short, O production and T2's later blocks are cut first.
