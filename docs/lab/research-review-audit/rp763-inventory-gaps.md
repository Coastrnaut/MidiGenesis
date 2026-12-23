# RP-763: gaps of the idea inventory (group R71, 2026-12-23)

Status: finished 2026-12-23. Reading only: no build, test, product program or provider was run. All destinations are
proposals; no ledger was changed.

## Lost ideas worth doing now (best first)

"Lost" means: no item in either ledger asks for it in its acceptance. I searched by the idea's number and by at least two
different words. An item may still name the idea; then it is said below.

1. **Do not freeze the window on a slow disk (R-IDEA-43632).** When a person undoes, exports or closes while a save is
   running, the window waits for that save with no time limit (`src/gui/document.cpp:190-203` and `:245` on main).
   A comment there says the wait is on purpose. The idea is filed under MG-1092, which passed and does not ask for a
   limit. *Gain:* a person with a slow or lost drive sees a message and keeps their work instead of a frozen window.
   *Destination:* a new engineering id.
2. **Run list for the open equivalence checks (R-IDEA-0054, and the E04 half of 32270).** Engineering dropped them from
   MG-1903 with the words "Route them to the research run queue"; no research item names them. They are: one full E04
   development run, the E17 seam-table check, the 480-row E44 case, the full E50 run and planted E51 cases where the
   checkers must agree. *Gain:* the paper can say that the C++ versions give the same numbers in these cases, or name
   the ones that do not. *Destination:* one new RP item. All five are offline and cost no money.
3. **Write down which defaults stay, and why (R-IDEA-5309, 5310, 5311, 22718).** Three choices were to be made
   "after the experiment". E11: the pass result differed in 0 of 48 pools, by construction (`manuscript.md:1091`). E29: no
   brief gave a difference, 0 of 24 (`:1148`). E48: the part with stored critiques was not run (`:1097`). *Gain:* a reader
   learns that the default ranker, the limit of 3 critique turns and the critique guard (not optional, see `rp779-defaults.md`) are choices, not
   measured results. *Destination:* one new RP item that records the three choices in one table.
4. **Let album songs point to the album's motif (R-IDEA-30102).** Each song file still holds its own copy of the
   motif; the plan language has no word for "take it from the album" (`src/mgl/parser.cpp:19-26`). The album check only
   compares afterwards (`src/composer/album_slots.cpp:93-105`). *Gain:* a musician corrects a motif once and every song
   follows. *Destination:* a new engineering id; it is filed under MG-1071, which passed without it.
5. **Measure MIDI output timing while the studio is busy (R-IDEA-30146).** MG-3804 (passed) reports delay and jitter but does not ask for load.
   *Gain:* a musician who drives outside instruments knows whether the beat stays steady during generation.
   *Destination:* a new engineering id, or an added line in a new item next to MG-3804.
6. **Two small faults in our own records (R-IDEA-10247 and 30763).** The acceptance or title text of 20 research items
   (RP-005 to RP-024) has broken characters, and `paper/tools/integrate.py:476` cuts reviewer remarks at 400 characters,
   which 24 of the 41 remarks in `counterarguments.md` reach. *Gain:* a reader of the paper's evidence sees the whole
   counter-argument. *Destination:* one short RP item for the ledger's keeper.
7. **A short section on lessons for the next study (R-IDEA-10803).** Neither paper has such a heading; the limits are in
   Section 8. *Gain:* a reader sees which rule each failure led to. *Destination:* one RP item, only if the owner wants
   the paper to grow.

I stop at seven. The other ideas that I call lost (2118, a speed test on a second machine) are not worth it now.

**One correction that is planned but incomplete.** The screen for borrowed melodies still says that its limit is
uncalibrated "until experiment E04 reports" (`src/analysis/originality_screen.cpp:329`,
`src/cli/studio/studio_screen.cpp:166`, `src/mcp/tools/inspection_tools.cpp:627`). E04 has reported (`manuscript.md:1142`)
and gave no miss rate for this limit (RP-372). MG-2155 (pending) will change the wording but does not mention E04. Proposal:
add to MG-2155 that the words "until E04" go.

## Verdict on the acceptance of RP-763

| Point | Result |
|---|---|
| Each coverage row reads in full or names what was not read | Met by the dated note of 2026-12-12 at the end of `idea-inventory/packet.md`: 1,517 of 1,537 files in full, 20 are binary MIDI. I did not count again |
| Each entry of the missing lists has a destination | Met with this page: 122 of 122 listed ideas have a state and a destination below. The 1,879 ideas without a home on 2026-12-11 now all have at least one item or a written verdict in `merged/` (`rp763/trace71.tsv`) |
| The two discrepancies are closed | Met. R-IDEA-5313: both parts passed (MG-1279, MG-1280). R-IDEA-4158: the check exists in the code; its open part is MG-2649 |

"Has a destination" is weaker than "is covered". An item that names an idea can leave it out of its acceptance; numbers 1, 2
and 4 above are such cases.

## Planted statements

- P1 (true): the method answers *exists*: MG-1279 passed (`studio song create --accept-plan-value`). Correct.
- P2 (false): the method answers *exists*: MG-1225 passed (opt-in AI mark). So the statement was shown to be false. Correct.

## Counts

| Group | Ideas | exists | planned | partly | rejected | lost | open or moot |
|---|---|---|---|---|---|---|---|
| The six missing lists | 122 | 24 | 76 | 11 | 5 | 5 | 1 |
| Other ideas with no item naming them | 113 | 11 | 68 | 11 | 6 | 5 | 12 |

By script over the 3,902 rows of `rp763/trace71.tsv`: 139 rows (138 ideas, one is listed twice) are named by no item
in either ledger. 25 of them are in the six lists; the other 113 are in the second table. For most of them another
item asks the same thing in other words.

**Items to decide as a group.** 34 of the 76 planned rows point to an engineering item of the ended experiment
programme that is still pending (the MG-77x to MG-82x records and their "residual acceptance" items). The experiments ended
on 2026-12-12. Whether these items should run, close or stay parked is one decision for the owner, not 34.

## Asks that engineering handed to research

17 engineering items carry the note "Research-only ACs removed". The note says that research does the work. I looked for a
research home for each by two or more words:

| Engineering item | What was handed over | Research home |
|---|---|---|
| MG-1903 | open equivalence checks | none: lost, number 2 above |
| MG-1473 | method for two melody measures (OPP-02, OPP-06) | none found |
| MG-1489 | sources for the constants in the metrics | none found; RP-722 is near (hand-set ranges) |
| MG-1484 | which metrics a loop may not read | RP-517 pending |
| MG-1709 | how often merges clash | RP-507 and RP-543 pending |
| MG-1877, MG-1890, MG-1933 | links that share authors; faults of the citation matcher | RP-735 pending, these parts done |
| MG-1888, MG-1978 | double register entries; reasons for uncounted links | RP-384 and RP-388 pending |
| MG-1906 | reruns on the new corpus | RP-405: "not-worth-it" |
| MG-1919, MG-2271 | a measure for drum-only changes | RP-750 pending is near; not confirmed |
| MG-1935 | check that cited lines are from the recorded version | RP-735 pending, open part |
| MG-1714, MG-1872, MG-1953 | past or one-time work, or wording | not looked for further |

Proposal: the item for number 2 also takes the asks of MG-1473 and MG-1489, or records why not.

## Filed under a passed item that does not cover them

- R-IDEA-43632 and R-IDEA-30102: numbers 1 and 4 above.
- R-IDEA-42214 (a control for how far a variation moves from its theme): filed under MG-1071, which only reports the relation.
  RP-534 (pending) asks for almost the same for sections of a plan. *Partly.*
- R-IDEA-40620, 6425 and 31519 (`FOLLOW TRACK` has no effect): MG-1401 passed and gives a warning; its spec says that making it
  work is out of scope (`specs/1401-.../spec.md:89`). *Rejected, with a warning.* The option `--drums-follow-parts` (MG-3830)
  does part of it.

I read these by hand because their items looked too narrow. The other rows whose item is closed were not read one by one.

## The 122 ideas of the six lists

Source paths are under `docs/lab/` at commit `58868b246` (many files moved later). "Decide with the group": see above. A
passed or pending item was compared by its acceptance text, not by its code, unless a code line is given.

| Idea | What it asks | Source | State | Evidence | Destination |
|---|---|---|---|---|---|
| 0002 | Oracle uses a different algorithm from the product where one exists (exact Wilcoxon by ... | round8/oracle-independence.md:20-26 | exists | MG-1047 (statistics) and MG-1049 (theory) pass | none needed |
| 0003 | Every oracle carries hand-checked goldens from published tables, worked examples or hand ... | round8/oracle-independence.md:27 | exists | MG-1047 pass; its own text names one sample still without a golden value | none needed |
| 0004 | Before a Python oracle is removed, the C++ oracle and the Python oracle agree on all D, S and ... | round8/oracle-independence.md:28 | exists | MG-1048 pass | none needed |
| 0005 | No shared constants or tables: critical values, tie tables, key profiles and chord ... | round8/oracle-independence.md:29 | exists | MG-1049 pass; cmake/OracleIndependence.cmake:41 refuses product headers | none needed |
| 0006 | Tolerances are stated in advance and never widened: exact methods match exactly, bit equality ... | round8/oracle-independence.md:30 | exists | MG-1048 pass | none needed |
| 0007 | Research reviews each oracle spec before implement (R1-R6, cited sources, hand check of a ... | round8/oracle-independence.md:31 | exists | done as reviews: research-review-audit/r8-oracle-protocol-review.md and -2.md | none needed |
| 0010 | Bootstrap oracle needs two checks: (a) exact recomputation of percentile, cluster and BCa ... | round8/inventory-review.md:16-20 | exists | MG-1048 pass | none needed |
| 0011 | Effective-number eigenvalues in the oracle come from a different method than the product's ... | round8/inventory-review.md:10 | planned | MG-2139 AC-1 pending | keep MG-2139 |
| 0013 | Research deletes its own docs/lab Python only after rerunning its workflow once with the C++ ... | round8/inventory-review.md:27-30 | planned | RP-429 pending | keep RP-429 |
| 0014 | Retire finished one-off studies (cookbook, params, songs, ep-pilot, rp166-rp173 one-shots ... | round8/inventory-review.md:34 | exists | RP-302 done | none needed |
| 0033 | Move the shared experiment modules (evidence.py, validity.py, run_experiment.py, studio.py ... | round7/python-simplification-input.md:22 | exists | MG-1082 pass | none needed |
| 0038 | C2 / FZ-06: after each run, check that every recorded call names the frozen release ... | round7/baseline-readiness-note.md:27-31 | planned | MG-1833 AC-2 pending | keep MG-1833 |
| 0043 | Add a wording note to MG-965 because amendment 003's "studio.py stays byte-unchanged before ... | round7/baseline-readiness-note.md:35-40 | exists | MG-2766 AC-2 pass | none needed |
| 0044 | The new C++ runner is about 2.5x slower than the old one on E06/E29; make runner speed a cycle ... | round7/baseline-readiness-note.md:45-46 | planned | MG-2083 AC-2 pending (speed report) | keep MG-2083 |
| 0047 | Copy the frozen bin-root release folder, the build record and freeze-env.json to the private ... | round7/baseline-readiness-note.md:150-151 | partly | copy of the frozen program: RP-419 pending; public deposit held by the owner (RP-487) | keep RP-419 |
| 0054 | Close the remaining Track C limitations: one manual full-D E04 run, the E17 record vs lab ... | round7/equivalence-review-2026-12-08.md:82 | lost | MG-1903 dropped it for a research run list; no research item names it | new RP item (top list, 2) |
| 0056 | E15: recheck the tool-safety fuzz stack overflow seen on a slot build on the gate's Release ... | round7/equivalence-review-2026-12-08.md:85 | partly | fuzz recheck: RP-661 done; port of the C22 key reading: no item found | not worth it: the RC1 runs are over |
| 0060 | Quiet windows for timing-sensitive entries (E46, E41, E49) with nothing else on the machine ... | round7/run-readiness-matrix-2026-12-08.md:82-86 | open | MG-1764 pass and MG-1765 to MG-1768 pending cover the runner; I found no throttle signal in the parts I read | not worth it until a timing study is planned |
| 0062 | Budget every paid study or arm with two figures, the worst-case reservation the guard checks ... | round7/run-readiness-matrix-2026-12-08.md:75 | planned | MG-1378 pending (reservation beside measured use) | keep MG-1378 |
| 0064 | Study S2: role-based coordinated agents vs one generalist vs independent serial roles, matched ... | round7/study-draft.md:22 | planned | RP-331 pending, blocked | keep RP-331 |
| 0066 | Study S4: plan vs seed sensitivity (variance share of note distance from plan vs seed ... | round7/study-draft.md:24 | partly | RP-316 done with a limit (study never run); RP-355 measured the plan's share offline | none needed |
| 0069 | Later studies S7 section-aware planning, S8 album bible and S10 edit safety (S9 reproduction ... | round7/study-draft.md:27 | partly | no item for the group of later studies; S9 is RP-541; edit safety is RP-509 | not worth it: the programme ended 2026-12-12 and each topic has its own item |
| 0070 | Common protocol for new studies: brief as the unit, at most one primary per study and five per ... | round7/study-draft.md:7-15 | planned | RP-299 pending, a duplicate of RP-203 | keep RP-203 |
| 1064 | R6-076 Unattended evidence pipeline `run-all`: every registered entry in dependency order ... | round6/prompts.md:5276 | planned | tool built; MG-3403 pending for the real run | keep MG-3403; decide with the group (see below) |
| 1065 | R6-077 Crash-resumable pipeline journal: append-only hashed stage records, atomic writes ... | round6/prompts.md:5355 | planned | tool built; MG-3286 pending for the real run | keep MG-3286; decide with the group (see below) |
| 1066 | R6-078 Pipeline self-check (preflight and postflight): entry and fixture hashes, evidence ... | round6/prompts.md:5433 | planned | tool built; MG-3287 pending for the real run | keep MG-3287; decide with the group (see below) |
| 1067 | R6-079 Hashed canonical evidence bundle with a content root separate from volatile environment ... | round6/prompts.md:5510 | planned | tool built; MG-3288 pending for the real run | keep MG-3288; decide with the group (see below) |
| 1068 | R6-080 Clean-room rebuild check: fresh detached worktree build and pipeline rerun compared ... | round6/prompts.md:5588 | planned | tool built; MG-3408 pending for the real run | keep MG-3408; decide with the group (see below) |
| 1069 | R6-081 Per-table and per-number W3C PROV-JSON lineage records with `lineage query` and ... | round6/prompts.md:5666 | planned | tool built; MG-3409 pending for the real run | keep MG-3409; decide with the group (see below) |
| 1070 | R6-082 Results v2 tables rendered only from result files into marked fragments (rounding half ... | round6/prompts.md:5743 | planned | tool built; MG-3294 pending for the real run | keep MG-3294; decide with the group (see below) |
| 1071 | R6-083 Manuscript drift check of marked table and number regions plus hand-typed numerals in ... | round6/prompts.md:5821 | planned | tool built; MG-3431 pending for the real run | keep MG-3431; decide with the group (see below) |
| 1074 | R6-090 Paper v2 evidence pack assembly: one command runs pipeline, self-check, bundle ... | round6/prompts.md:6057 | planned | tool built; MG-3297 pending for the real run | keep MG-3297; decide with the group (see below) |
| 1113 | Agent build and test discipline: below-normal priority, 8 jobs, a `call exit` wrapper for the ... | round6/prompts.md:47 | partly | working rules are in CLAUDE.md; stale-test check at cmake/QualityGate.cmake:91 | not worth it: process rule |
| 1116 | Blocker rule for feature agents: stop with truthful resume instructions after three failed ... | round6/prompts.md:75 | exists | working rules for agents (CLAUDE.md, briefs) | not worth an item: process rule |
| 1117 | Fixed final report format from each feature agent to the lead (slot, skills, checklist counts ... | round6/prompts.md:77 | exists | working rules for agents (CLAUDE.md, briefs) | not worth an item: process rule |
| 1125 | Optional cross-toolchain or second-machine arm for the determinism census (E01) and the ... | round6/prompts.md:1960 | planned | MG-1920 AC-3 pending | keep MG-1920 |
| 1126 | Optional power-cut arm for the kill-and-recover experiment E08 | round6/prompts.md:2192 | planned | MG-1896 AC-1 pending; needs the owner's machine (RP-406) | owner decision, already in RP-406 |
| 1127 | Optional third-party MIDI reader arm for E07 | round6/prompts.md:2347 | planned | MG-1916 AC-1 pending | keep MG-1916 |
| 1128 | Optional OS packet capture (pktmon or ETW) arm for egress checks in E15 and the pipeline ... | round6/prompts.md:3348 | planned | MG-1343 AC-1 pending | keep MG-1343 |
| 1129 | Optional detached signature of the evidence bundle with an owner key | round6/prompts.md:5534 | planned | MG-1773 AC-4 pending | keep MG-1773 |
| 1131 | Optional live provider arms: host-injected Claude or loopback Qwen through the studio CLI, and ... | round6/prompts.md:4519 | planned | MG-1341 pending | keep MG-1341; each run needs a money cap |
| 2116 | Optional paid or live-local model arms for the offline harnesses (brief robustness, E42, E50 ... | round6/prompts.md:8975 | planned | MG-1341 pending | keep MG-1341; each run needs a money cap |
| 2117 | Live LLM critic arm for E47 planted-fault critique pairs (mock only for pass; live arm needs ... | round6/prompts.md:10237 | planned | live arm: MG-1341 pending; the offline part is MG-803 | keep MG-1341 |
| 2118 | Optional second-host arm of the E46 performance scaling census (needs owner hardware) | round6/prompts.md:9780 | lost | MG-802 covers one machine only; RP-541 covers equal output on a second machine, not speed | not worth it: needs a second machine and no sentence depends on it |
| 2119 | Add the read-only evaluate_critique_support and MGL grammar MCP tools to in-app role tool ... | round6/prompts.md:9930 | exists | MG-2172 AC-1 pass | none needed |
| 2120 | Turn boundary-aware melody and transition generation on by default once E17 reports (opt-in ... | round6/prompts.md:12284 | rejected for now | E17 gave no difference (0 of 24 songs); MG-3822 pending and parked: only with new evidence or an owner decision | keep MG-3822 |
| 2121 | Product defects found by the metamorphic (E41), fuzz (E49) and theory-checker (E51) censuses ... | round6/prompts.md:9054 | planned | RP-315 pending: each E41, E49 and E51 defect traced to a fix | keep RP-315 |
| 2123 | Cross-compiler hash comparison (local MSVC vs CI VS 2022 golden agreement) as a reported ... | round6/prompts.md:14305 | planned | MG-1927 AC-1 pending | keep MG-1927 |
| 2124 | P3 conflict-free shared source registers (RP-167 P3), left out of the process-tooling feature ... | round6/prompts.md:14536 | partly | RP-174 done as a specification only; shared files still conflict | not worth it: one merger now handles them |
| 3234 | Treat shared append-only registries (CMake source lists, ctest registration, MCP tool table ... | round6/ledger-proposal.json:8 | exists | merge rule used by the lead; RP-167 done | not worth an item: process rule |
| 4001 | Five evidence weights (contrast, census, check, by_construction, reanalysis); only a contrast ... | round6/experiments-r6.md:9 | planned | MG-3429 pending (claim table on real results) | keep MG-3429; decide with the group |
| 4070 | Paper v2 evidence pack: Results v2, a before/after claim table, a reproduce step for every ... | round6/round6-plan.md:1-7 | planned | MG-826 pending | keep MG-826; decide with the group |
| 4077 | Theme T1: Experiment harness and evidence flow: one runner that freezes entries and pins ... | round6/round6-plan.md:38-48 | planned | MG-827 pending is the last record of this theme | keep MG-827; decide with the group |
| 4080 | Theme T5: Detector and validator calibration instruments (planted-transform suite, all-voices ... | round6/round6-plan.md:86-96 | planned | MG-770 pending is the last record of this theme | keep MG-770; decide with the group |
| 4081 | Theme T6: Reproducibility: build provenance per revision, plan replay, archive data-only ... | round6/round6-plan.md:98-108 | planned | MG-772 pending is the last record of this theme | keep MG-772; decide with the group |
| 4082 | Theme T7: Plan-field realisation and seams: recurrence ceilings, TENSION and CADENCE, seam ... | round6/round6-plan.md:110-120 | planned | MG-785 pending is the last record of this theme | keep MG-785; decide with the group |
| 4083 | Theme T8: Export fidelity: package drop report and lossless decompile of same-pitch overlaps | round6/round6-plan.md:122-132 | exists | MG-774 pass | none needed |
| 4084 | Theme T9: Telemetry and budget: audit fields and export, pinned model id, completion check and ... | round6/round6-plan.md:134-144 | planned | MG-778 pending is the last record of this theme | keep MG-778; decide with the group |
| 4085 | Theme T10: Privacy measurement: tool-result redaction and loopback-bind check, canary test | round6/round6-plan.md:146-156 | planned | MG-779 pending is the last record of this theme | keep MG-779; decide with the group |
| 4086 | Theme T11: Edit contracts: note-level section locks, declared scope and a semantic merge check | round6/round6-plan.md:158-168 | planned | MG-775 pending is the last record of this theme | keep MG-775; decide with the group |
| 4087 | Theme T12: Selection and metric honesty: conflict diagnostic, Chebyshev ranking, unknown ... | round6/round6-plan.md:170-180 | planned | MG-782 pending is the last record of this theme | keep MG-782; decide with the group |
| 4089 | Theme T14: Persistence: CLI and MCP promote and merge, kill-and-recover experiment | round6/round6-plan.md:194-204 | planned | MG-773 pending is the last record of this theme | keep MG-773; decide with the group |
| 4091 | Theme T16: Autonomous evidence pipeline: one unattended command, crash-resumable journal ... | round6/round6-plan.md:266-276 | planned | MG-786 pending is the last record of this theme | keep MG-786; decide with the group |
| 4092 | Theme T17: Reproducible paper build: per-table lineage, Results v2 tables, manuscript drift ... | round6/round6-plan.md:278-288 | planned | MG-796 pending is the last record of this theme | keep MG-796; decide with the group |
| 4093 | Theme T18: Autonomous song production loop: controller, stop rules, decision log, fault ... | round6/round6-plan.md:290-300 | planned | MG-787 pending is the last record of this theme | keep MG-787; decide with the group |
| 4094 | Theme T19: Album coherence instruments: motif map with chance baseline, song-to-song ... | round6/round6-plan.md:302-312 | planned | MG-788 pending is the last record of this theme | keep MG-788; decide with the group |
| 4095 | Theme T21: Agent tool-use safety: tool contract audit, schema fuzzing, propose-only and ... | round6/round6-plan.md:314-324 | planned | MG-797 pending is the last record of this theme | keep MG-797; decide with the group |
| 4096 | Theme T23: Statistical honesty tooling: power/MDE, TOST, multiplicity registry, cluster ... | round6/round6-plan.md:326-336 | planned | MG-822 pending is the last record of this theme | keep MG-822; decide with the group |
| 4097 | Theme T24: Metamorphic and property-based robustness: relation library, shrinking harness ... | round6/round6-plan.md:338-348 | planned | MG-798 pending is the last record of this theme | keep MG-798; decide with the group |
| 4098 | Theme T25: Metric construct validity: graded planting classes, construct statistics, metric ... | round6/round6-plan.md:350-360 | planned | MG-807 pending is the last record of this theme | keep MG-807; decide with the group |
| 4099 | Theme T26: Headless performance benchmark suite and a scaling census | round6/round6-plan.md:362-372 | planned | MG-802 pending is the last record of this theme | keep MG-802; decide with the group |
| 4100 | Theme T27: Critique faithfulness: statement splitter, critique-check command and guard, fact ... | round6/round6-plan.md:374-384 | planned | MG-803 pending is the last record of this theme | keep MG-803; decide with the group |
| 4101 | Theme T28: MGL language robustness: generated grammar, fuzz harness, format round-trip ... | round6/round6-plan.md:386-396 | planned | MG-805 pending is the last record of this theme | keep MG-805; decide with the group |
| 4102 | Theme T29: Music-theory checker validation: frozen definitions, one key-estimate module ... | round6/round6-plan.md:398-408 | exists | MG-808 pass | none needed |
| 4103 | Theme T30: Claude Code sessions as experiment operators: guide, wrapper, hash-chained ... | round6/round6-plan.md:410-420 | planned | MG-810 pending is the last record of this theme | keep MG-810; decide with the group |
| 4104 | Theme T31: Recorded LLM plans: corpus loader, sealed holdout authoring, key-parser merge and ... | round6/round6-plan.md:218-228 | planned | MG-776 pending is the last record of this theme | keep MG-776; decide with the group |
| 4109 | Third-party reader arm (music21 or Partitura) re-reading MIDI and MusicXML exports for a ... | round6/round6-plan.md:529 | planned | MG-1916 AC-1 pending | keep MG-1916 |
| 4110 | Cross-machine and cross-compiler determinism: harvest CI (VS 2022) vs local fingerprints and ... | round6/round6-plan.md:530 | planned | MG-1920 AC-3 pending | keep MG-1920 |
| 4111 | Owner hardware power-cut arm for persistence (E08) and failed-fsync tests on Windows/NTFS | round6/round6-plan.md:530 | planned | RP-406 pending; MG-1896 pending | owner decision, already in RP-406 |
| 4112 | OS packet capture (pktmon or ETW) during offline runs, startup, idle and declined consent | round6/round6-plan.md:531 | planned | MG-1343 AC-1 pending | keep MG-1343 |
| 4115 | Matched three-arm LLM study: LLM writes MGL vs LLM writes notes directly vs direct notes with ... | round6/inventory.md:224-226 | planned | RP-333 pending, blocked on a direct-notes arm in the bench | keep RP-333 |
| 4116 | Prose-to-targets fidelity of LLM-written plan fields on paraphrased briefs vs the offline ... | round6/inventory.md:227-228 | planned | MG-799 pending (offline reader only); model reading is in RP-334 | keep both |
| 4117 | LLM repair with validator text vs blind resample vs self-critique at equal call budget, per ... | round6/inventory.md:259-260 | planned | RP-511 pending: needs an owner-approved model run | keep RP-511 |
| 4122 | Training-free realiser vs checked LLM-only route on the same plan at matched samples (k = 8 ... | round6/inventory.md:300-302 | planned | RP-333 pending, blocked on a direct-notes arm in the bench | keep RP-333 |
| 4125 | Human-referenced bands: compute chord-tone and hook bands from a lawful user-supplied corpus ... | round6/inventory.md:374-377 | planned | MG-1489 AC-1 pending | keep MG-1489 |
| 4127 | Make genre-specialist tempo ranges soft like the paper says | round6/inventory.md:415-416 | planned | MG-2625 AC-4 and AC-5 pending; RP-722 pending | keep both |
| 4128 | Role-rhythm ablation: drums and bass with vs without shared role context on kick-bass alignment | round6/inventory.md:417-419 | planned | RP-331 pending names this arm | keep RP-331 |
| 4130 | Update the paper C18 claim, node and RQ18 status to the shipped album layer | round6/inventory.md:457-458 | exists | RP-293 done | none needed |
| 4131 | Single-agent variant with the same role partition, tools and budget as the matched baseline ... | round6/inventory.md:506 | planned | RP-331 pending names this arm | keep RP-331 |
| 4132 | Offline uncoordinated vs coordinated roles (shuffled engine assignment, REGISTERs dropped) to ... | round6/inventory.md:507 | planned | RP-331 pending names this arm | keep RP-331 |
| 4134 | Plan-adherence ablation for roles: correct, perturbed and no plan, mocked then capped | round6/inventory.md:509 | planned | plan taken away or changed: RP-503 pending; the roles side is RP-331 | keep RP-503; add the word "roles" |
| 4135 | Concurrent role edits through the workspace by two principals (extends X4) | round6/inventory.md:510 | partly | MG-775 pending (edit study); two people editing at once: RP-406 pending | keep both |
| 4136 | Seeded-fault diagnosis harness: no tools vs injected facts vs tool calls, scored against an ... | round6/inventory.md:535 | planned | RP-341 pending, blocked on a money cap | keep RP-341 |
| 4137 | Supported-diagnosis rule: role findings must cite a recorded tool-result id; count uncited ... | round6/inventory.md:536 | exists | MG-2705 pass | none needed |
| 4138 | Rerun X4 through the bounded note-patch path with dangling ids and mixed lock order | round6/inventory.md:538 | partly | MG-775 pending (edit study); two people editing at once: RP-406 pending | keep both |
| 4139 | Diagnose and revise against a style band instead of the song's own median, and test for ... | round6/inventory.md:539 | planned | MG-2019 AC-1 pending | keep MG-2019 |
| 4143 | Rebase-on-stale for disjoint proposals (three-way merge then re-check) and its completion rate | round6/inventory.md:621-622 | exists | MG-2169 pass (merge on request) | none needed |
| 4145 | MusicXML structure audit over the bundle exports of the 24 briefs before and after the drop fix | round6/inventory.md:660-661 | rejected | RP-405: "not-worth-it", the old programme ended | none needed |
| 4146 | Owner-run second-machine archive transfer with canonical byte comparison | round6/inventory.md:692-694 | exists | MG-1834 pass | none needed |
| 4148 | Promote and merge in the CLI and MCP command registry, then measure merge conflict rates on ... | round6/inventory.md:698-700 | partly | commands exist (MG-1709 note: met by MG-654); the conflict rate is with RP-507, pending | keep RP-507 |
| 4155 | Same Qwen weights under two runtime or quantisation settings, 3 wordings x 5 repeats: spread ... | round6/inventory.md:849-851 | rejected | RP-343: "not-worth-it", the papers claim nothing about other models | none needed |
| 4156 | Locality arm: the same open weights run locally and through one hosted endpoint | round6/inventory.md:852-853 | rejected | RP-343: "not-worth-it", the papers claim nothing about other models | none needed |
| 4158 | Cap-hit counter and a per-role "share left vs plan need" check before multi-call steps ... | round6/inventory.md:889-890 | planned | MG-2649 AC-5 pending | keep MG-2649 |
| 4160 | Pools of 64 with two deliberately conflicting objectives to test whether Pareto retention ever ... | round6/inventory.md:954 | partly | RP-599 pending asks for conflict on the ranked pool, not for a pool of 64 | keep RP-599 |
| 4164 | Base-rate audit: screen existing LLM-planned outputs against the project fixture corpus ... | round6/inventory.md:982 | planned | RP-372 pending | keep RP-372 |
| 4176 | Portable sin, cos, log and Box-Muller so engines do not depend on the C math library | round6/paper-code-mismatches.md:262-266 | exists | src/core/portable_math.cpp:1 (sin, cos, log; MG-3786) | none needed |
| 5283 | Optional extension: second toolchain or machine for the E01 determinism census (cross-compiler ... | round6/tools/build_proposal.py:1035 | planned | MG-1920 and MG-1927 pending | keep both |
| 5284 | Optional extension: power-cut arm for the E08 kill-and-recover study | round6/tools/build_proposal.py:1035 | planned | MG-1896 AC-1 pending; needs the owner's machine (RP-406) | owner decision, already in RP-406 |
| 5286 | Optional extension: operator-authored plans vs direct note lists (former R6-227, E61, D3 M12) | round6/tools/build_proposal.py:1039 | planned | RP-333 pending names it | keep RP-333 |
| 5306 | Retire the cycle 6 plan generator once its rendered outputs are archived (Python closure) | round6/tools/build_proposal.py:1 | planned | MG-1722 AC-3 pending | keep MG-1722 |
| 5307 | Decide after E17 reports whether the boundary-aware melody and transition engines become the ... | round6/tools/r6_features.py:810 | rejected for now | E17 gave no difference (0 of 24 songs); MG-3822 pending and parked: only with new evidence or an owner decision | keep MG-3822 |
| 5308 | Calibrate the originality-screen threshold (0.35 kept as uncalibrated until E04) and record ... | round6/tools/r6_features.py:293 | partly | MG-2155 pending words the threshold as not calibrated; E04 has reported, no calibration item | add the E04 result to MG-2155 (see below) |
| 5309 | Choose the default ranker once E11 reports (default unchanged until then) | round6/tools/r6_features.py:321 | lost | the experiments ended without a reason to change; no item records the choice | new RP item (top list, 3) |
| 5310 | After E29, replace the fixed 3-round critique bound (kMaxWorkflowCritiqueRounds) with the ... | round6/tools/blocks/a2_autonomous_production.py:574 | lost | the experiments ended without a reason to change; no item records the choice | new RP item (top list, 3) |
| 5311 | Make the critique commentary guard the default if stored LLM critiques turn out mostly ... | round6/tools/blocks/a6_cost_critique.py:108 | lost | the experiments ended without a reason to change; no item records the choice | new RP item (top list, 3) |
| 5312 | Fix the remaining export drops beyond the same-pitch overlap (report all now, others listed ... | round6/tools/r6_features.py:526 | planned | MG-2118 pending | keep MG-2118 |
| 5313 | Let the studio GUI offer the plan-vs-brief accept choice through the same acceptPlanValue field | round6/tools/r6_features.py:417 | exists | MG-1279 pass (command line), MG-1280 pass (window) | none needed |
| 5318 | Hand the paper-text versus code drift list (G13) to the research lead instead of engineering ... | round6/tools/build_proposal.py:1160 | exists | RP-274 done | none needed |
| 5319 | Sign the evidence bundle with a detached owner-key signature (optional extension; hash only in ... | round6/tools/blocks/a1_evidence_pipeline.py:240 | planned | MG-1773 AC-4 pending | keep MG-1773 |
| 5321 | Research lead adds r6:table and r6:num markers to the manuscript so the drift check can cover ... | round6/tools/blocks/a1_evidence_pipeline.py:357 | planned | MG-3431 AC-3 pending; the two papers hold no such marker today | keep MG-3431; decide with the group |
| 5323 | Allow BCa and Newcombe intervals in registered entries (kept in the stats package but excluded ... | round6/tools/blocks/a4_redteam_stats.py:250 | exists | MG-1129 pass | none needed |
| 5324 | Offer the critique-check MCP tool inside the in-app role tool subsets (within the 20-tool cap) | round6/tools/blocks/a6_cost_critique.py:284 | planned | MG-2176 pending | keep MG-2176 |

## The other 113 ideas that no item names

Paths are under `docs/lab/` as the inventory recorded them.

| Ideas and source lines | What they ask | State | Evidence | Destination |
|---|---|---|---|---|
| 30338 (paper/archive/review-wave1/agents.md:35); 30502 (paper/assertionoutline.md:17); 30919 (paper/manuscript.md:740-741); 31054 (paper/technical-report.md:150) | Force a local model to write only valid plan text | planned | MG-1254 pending; RP-336 pending | keep both |
| 30453 (paper/argument-nodes/C20.md:2-5); 30933 (paper/manuscript.md:609-612); 31036 (paper/technical-report.md:853); 11127 (research-review-audit/c05-c20-manuscript-edits.md:28-31); 11244 (research-review-audit/lit-sweep-2026-12.md:126-128); 22750 (paper/evidence/literature/screening-C20.csv:22); 32196 (round6/tools/build_proposal.py:1171) | Does the local model, or any model, repeat its answer | planned | RP-344 pending; hosted model answered there, local model needs a local run | owner decision, already in RP-344 |
| 40803 (paper/archive/reread-audit/reread-C03.json:1446-1450); 30524 (paper/assertionoutline.md:169); 13112 (research-review-audit/rev08-toulmin.json:1069-1177); 22711 (paper/evidence/literature/screening-C04.csv:14); 43913 (research-review-audit/midi-tooluse-traces.md:229-234) | Separate roles against one agent with the same budget | planned | RP-331 pending, blocked | keep RP-331 |
| 13201 (research-review-audit/rev17-findings.csv:52) | Count wrong refusals and slips at role borders | planned | RP-332 pending (rate per role) | keep RP-332 |
| 30370 (paper/archive/review-wave2/cc.md:122) | How far a plan or a seed moves the notes | exists | RP-355 done: 0.514 between plans, 0.083 between seeds | none needed |
| 30633 (paper/candidate-studies.md:987-992) | Flat against layered plans | planned | RP-334 pending | keep RP-334 |
| 30634 (paper/candidate-studies.md:1078-1083) | Hooks by the model, by the engine, or both | rejected | RP-367: "not-worth-it" | none needed |
| 30622 (paper/candidate-studies.md:409-431) | Do reading tools help a model find planted faults | planned | RP-341 pending, blocked on a money cap | keep RP-341 |
| 30639 (paper/candidate-studies.md:1050-1055); 30730 (paper/counterarguments.md:358-361); 30554 (paper/assertionoutline.md:549) | Local against hosted models | rejected | RP-343: "not-worth-it" | none needed |
| 30859 (paper/findings-backlog.md:876-883) | The blocked model comparisons on free briefs | planned | RP-331 and RP-333 pending; the Claude against Qwen part is turned down in RP-343 | keep both |
| 30539 (paper/assertionoutline.md:353); 23103 (paper/evidence/literature/screening-redteam-C09.csv:417) | How often draft branches clash when merged | partly | RP-543 pending, partly measured; RP-507 pending | keep RP-543 |
| 22705 (paper/evidence/literature/screening-C02.csv:59); 13104 (research-review-audit/rev08-toulmin.json:1638-1726) | Repair with the checker's text against a plain new try | planned | RP-511 pending, needs an owner-approved run | keep RP-511 |
| 11509 (research-review-audit/rev06-16-internal-paper-plan.md:150-156) | One repair turn with codes only against two with full text | exists | MG-1964 pass: the repair turn now sends the full message | none needed |
| 22718 (paper/evidence/literature/screening-C06.csv:36) | Set the number of repair turns from measured curves | lost | same choice as 5310 | new RP item (top list, 3) |
| 30613 (paper/candidate-studies.md:520-523) | The model plans one limited edit | planned | RP-426 pending; study on hold by the owner | keep RP-426 |
| 40903 (paper/archive/reread-audit/reread-C09.json:355) | Mark music sources as music | exists | RP-279: true or false on all 501 links | none needed |
| 42201 (paper/sources.json:52); 42203 (paper/sources.json:4488); 42204 (paper/sources.json:36446); 30221 (paper/SOURCES.md:21-958) | Clean the source register | planned | RP-384 pending: 28 fixed, 5 kept, 101 left | keep RP-384 |
| 30222 (paper/SOURCES.md:5-17) | Missing hashes, copies and licences | planned | RP-374 and RP-384 pending | keep both |
| 40828 (paper/archive/reread-audit/reread-C07.json:444-450) | Check SeraEdit and the M6(GPT)3 plan against the published versions | planned | RP-285 pending | keep RP-285 |
| 13148 (research-review-audit/rev08-toulmin.json:1-6909 (contrary_checks of every reason)) | Wrong places in the contrary register | planned | RP-388 pending | keep RP-388 |
| 30763 (paper/counterarguments.md:43-50) | Reviewer text cut at 400 characters | lost | paper/tools/integrate.py:476 still cuts; 24 of the 41 entries in counterarguments.md reach the limit; RP-388 names another cut (80 characters) | top list, 6 |
| 22800 (paper/evidence/literature/screening-redteam-C02.csv:336); 22801 (paper/evidence/literature/screening-redteam-C02.csv:117-118); 22812 (paper/evidence/literature/screening-redteam-C04.csv:244); 22813 (paper/evidence/literature/screening-redteam-C03.csv:6-11); 22900 (paper/evidence/literature/screening-redteam-C05.csv:31); 22901 (paper/evidence/literature/screening-redteam-C05.csv:90); 22902 (paper/evidence/literature/screening-redteam-C05.csv:11); 22903 (paper/evidence/literature/screening-redteam-C05.csv:484); 22904 (paper/evidence/literature/screening-redteam-C07.csv:18); 23000 (paper/evidence/literature/screening-redteam-C08.csv:243); 23007 (paper/evidence/literature/screening-redteam-C08.csv:287); 23409 (paper/evidence/literature/screening-redteam-C13.csv:45); 23410 (paper/evidence/literature/screening-redteam-C13.csv:2); 23801 (paper/evidence/literature/screening-redteam-C20.csv:189) | Faults in the screening tables | planned | RP-648 and RP-649 pending; seeded second screening of 10 percent done | keep both |
| 23408 (paper/evidence/literature/screening-redteam-C13.csv:551) | Find lawful copies of unread works | planned | RP-390 pending | keep RP-390 |
| 13024 (research-review-audit/uncounted-direct-ratings.md:7-12) | Second reader for how direct a link is | open | RP-387 read 155 open links again; I did not check that these 45 are among them | ask in RP-387 |
| 23401 (paper/evidence/literature/screening-redteam-C13.csv:222) | Do the metrics mostly tell genres apart | open | near items RP-722 and RP-637; none asks this | add one sentence to RP-722 |
| 23402 (paper/evidence/literature/screening-redteam-C13.csv:470) | Does saving the same music in another form change a metric | exists | RP-531: simple saving again changes none | none needed |
| 23607 (paper/evidence/literature/screening-redteam-C16.csv:974) | Known measures of weak form on our songs | partly | RP-356 pending: measured; no lawful human reference | keep RP-356 |
| 13136 (research-review-audit/rev08-toulmin.json:4808-4862) | Are kept alternatives really different | partly | RP-359 pending; RP-568 done on six pools of 200 | none needed |
| 13139 (research-review-audit/rev08-toulmin.json:5158-5233) | Do range limits reduce overlaps | exists | RP-505 done: measured on 28 plans | none needed |
| 13140 (research-review-audit/rev08-toulmin.json:5320-5417) | Part-to-part measures against shuffled and real songs | planned | RP-358 pending; shuffled part done in RP-604 | keep RP-358 |
| 13145 (research-review-audit/rev08-toulmin.json:6545-6663); 30140 (agents/steering/2026-12-06.md:30); 32191 (round6/tools/build_proposal.py:1041) | Same output on a second machine | planned | RP-541 and MG-1920 pending | keep both |
| 13146 (research-review-audit/rev08-toulmin.json:6664-6736) | Swap one component and look at the direction | partly | swaps by accident: research-review-audit/engine-swap-in-results.md; the study itself: RP-367 "not-worth-it" | none needed |
| 13127 (research-review-audit/rev08-toulmin.json:3648-3724) | Are declared model abilities true | planned | RP-740 and RP-594 pending | keep both |
| 13107 (research-review-audit/rev08-toulmin.json:1727-1822) | Two coders for failure records | partly | RP-418 done (cautions); no second coder | not worth it: no paper number rests on the classes |
| 30568 (paper/assertionoutline.md:774) | How often are objective values unknown | planned | RP-600 pending | keep RP-600 |
| 31836 (round6/power-recheck.md:41) | Measure variety inside an album apart from motif links | open | RP-581 pending notes that no study tests variety and links together; it does not ask for a separate measure | add one sentence to RP-581 |
| 30417 (paper/archive/review-wave2/rse.md:116-147); 30583 (paper/assertionoutline.md:1024); 30757 (paper/counterarguments.md:641); 31056 (paper/technical-report.md:1680) | One complete study package with a lasting address | planned | RP-419 and MG-1897 pending; public deposit held by the owner (RP-487) | keep both |
| 7058 (paper/findings-backlog.md:157-164) | Use the independent checker's values first | open | MG-1106 pending ports the checker, but does not say which value leads | decide before the next study |
| 7009 (paper/README.md:24-38); 11301 (research-review-audit/paper-readme-draft.md:50-63); 11502 (research-review-audit/rev06-16-internal-paper-plan.md:59-79) | Evidence label on every paragraph | exists | paper/manuscript.md:123; paper/README.md:24 | none needed |
| 7033 (paper/deviations.md:209) | Recheck the fuzz test on the release build | exists | RP-661 done | none needed |
| 32270 (round7/equivalence-review-2026-12-08.md:84) | Same recheck, and one full E04 run | partly | recheck done (RP-661); the full E04 run is lost with 0054 | new RP item (top list, 2) |
| 43036 (research-review-audit/rp-225/census.tsv:6-20) | 15 Python tools: port, keep or retire | open | RP-429 covers analysis rules; I did not see these 15 named | ask engineering in RP-429 |
| 30122 (design/orchestration/percussion-specialist.md:71-73); 6594 (design/orchestration/percussion-specialist.md:69-76) | Check the drum key names against the official list | partly | MG-2078 AC-2 pending; RP-374: 47 names agree with two public lists, official text not read | keep MG-2078 |
| 30146 (owner/owner-validation.md:104-106) | MIDI output timing while the studio is busy | lost | no item in either ledger | top list, 5 |
| 6155 (reference/guides/build.md:218-222); 6308 (reference/guides/troubleshooting.md:46-47); 6160 (reference/guides/campaigns.md:7-9); 6390 (reference/mcp/end-to-end.md:15,61-67); 6273 (reference/guides/quickstart.md:12-13) | Clean machine, overnight run, Claude Desktop, screenshots | planned | RP-754 pending: the owner does two quick checks | keep RP-754 |
| 31509 (reference/mcp/end-to-end.md:10,41-57) | A real session that also composes, revises and exports | open | RP-448 pending asks for a recorded real session; composing and exporting in it is not named | add those steps to RP-448 |
| 6138 (reference/guides/ai-composer.md:249-253) | A lost answer after a proposal, with a real model | planned | RP-406 pending names it | owner decision, already in RP-406 |
| 6206 (reference/guides/pairwise-judge.md:52-55) | How often a model judge changes its mind | planned | RP-366 pending; no paper result depends on it | owner decision, already in RP-366 |
| 6242 (reference/guides/provider-privacy-notice.md:4-5) | Look at the providers' pages again from time to time | partly | RP-740 pending: guide text, no repeat date | add a date to RP-740 |
| 6246 (reference/guides/provider-privacy-notice.md:75-77) | LM Studio's own log of prompts on Windows | planned | RP-348 pending, answered by three other items | keep RP-348 |
| 6037 (process/documentation-modernization.md:47) | Generated reference pages for the code | rejected for now | documentation system parked by the owner (CLAUDE.md, 2026-12-10) | none needed |
| 32109 (round6/tools/blocks/a3_replay_toolsafety.py:66); 32137 (round6/tools/blocks/a5_metamorphic_validity.py:323); 32171 (round6/tools/blocks/a8_mgl_theory.py:446) | Real-model arms for three offline studies | planned | MG-1341 pending | each needs a money cap |
| 11507 (research-review-audit/rev06-16-internal-paper-plan.md:142) | Repeat the control study at whole-number levels | planned | RP-443 pending names it | keep RP-443 |
| 10242 (research-review-audit/agents-1210b/b103/part-2-endpoint-coverage-residuals.md:137) | New-build reruns of 11 entries | rejected | RP-405: "not-worth-it" | none needed |
| 10722 (research-review-audit/agents-1210b/b42-owner-decision-packet.md:40) | How much literature the paper answers for | exists | RP-393 done: owner ruled | none needed |
| 10831 (research-review-audit/agents-1210b/b70-r4-research-input.md:457) | Repairs before an entry is used again | planned | RP-315, RP-422 and MG-2101 pending | keep; not each of the six parts was traced |
| 10247 (research-review-audit/agents-1210b/b104-coverage-rows.tsv:148-167) | Broken characters in the research ledger | lost | still in 20 items, RP-005 to RP-024 | top list, 6 |
| 10803 (research-review-audit/agents-1210b/b60-discussion-draft.md:41-206) | A section on lessons for the next study | lost | no such heading in either paper; limits are in Section 8 | top list, 7 |
| 10807 (research-review-audit/agents-1210b/b60-discussion-draft.md:153-155) | Count a lesson as done only when its check passed | partly | the ledger rule on evidence says much the same | not worth an item: process rule |
| 10230 (research-review-audit/agents-1210b/b102/part-2-coverage-receipts-funds.md:90-108) | Small naming and booking repairs for the held study | open | RP-188 done; RP-198 and RP-200 use the names; not traced further | ask when the study starts again |
| 31108 (paper/v2/decision-rules.md:17-104); 31113 (paper/v2/how-to-read-the-rc1-reports.md:44-81); 31115 (paper/v2/how-to-read-the-rc1-reports.md:84-103); 31200 (paper/v2/placeholders.md:1-9); 31201 (paper/v2/rc1-discussion-rules.md:31-38) | Helper tools for writing up the RC1 runs | moot | RP-207 done: the write-up is finished | not worth it: no more RC1 text |
| 31734 (round6/ledger-proposal.json:8) | Shared lists with one-line additions | exists | same as 3234 | not worth an item: process rule |

## Not read, not checked

- About 3,660 of the 3,902 rows were judged by script only (does an item name the idea, and is that item closed). "Closed" there
  does not mean that the idea was built.
- For passed items I read the acceptance in the ledger, not the spec folder and not the tests, apart from MG-1401.
- For experiment themes (4077 to 4104) I looked only at the last record of the theme, not at each part.
- The source files of the ideas were not opened again; the text in the inventory was used. One source (30146) lies in a folder
  that I may not open.
- Six rows are *open* because I could not decide them: 0060, 13024, 23401, 7058, 43036, 10230. Two more are open because the near item
  does not name the ask: 31509, 31836.
- Whether the plan of an album is cut at 4,096 output tokens (R-IDEA-10602) was not settled. RP-468 (pending) is the near item.

## Method (written before the search)

- **Question.** Which ideas that the inventory of 2026-12-11 called missing or partly done exist now, are planned,
  were rejected, or are lost?
- **Ideas looked at one by one.** The six first-pass lists that RP-763 names (findings w25:38 to w25:43): the files
  `docs/lab/idea-inventory/parts/<part>/missing.md` for the parts a, b1, b2, c, d and e, and every row that
  `merged/ideas.tsv` marks "missing" or "partly done" in those parts.
- **Ideas looked at by script only.** The 1,879 ideas that had no destination in the packet. The script looks for the
  destination that later passes gave them and for its state in the ledgers today.
- **Fixed versions.** Engineering side: `origin/main` at `496b67fb6a`. Research side: `origin/research/paper` at
  `0671198db4`.
- **States.** *exists*: a passed item, or code at a named line, does what the idea asks. *planned*: an open item in one
  of the two ledgers covers it. *rejected*: a named text or owner decision turns it down. *partly*: one named part
  exists and another does not. *lost*: none of these was found by id and by at least two different words.
- **Rule for doubt.** A title that sounds alike is not enough: scope or acceptance must cover the idea. If I could not
  tell, the state is "open".

### Two planted statements, to test the method

- P1 (true): "The command line flag to accept a plan value (R-IDEA-5313) has an engineering id."
- P2 (false): "The opt-in AI mark in exported files (R-IDEA-22002) has no engineering id and is lost."

The method works only if it answers *exists* or *planned* for both.
