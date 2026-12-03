"""Round 6 design block A2: autonomous production loop and album coherence (R6-091..R6-105, E29..E32).

Research proposal only (research lead); engineering builds and runs these after the owner starts Round 6.
Extends, without duplicating: R6-012 recurrence ceilings, R6-014 seam metrics, R6-016 development detector,
R6-017 re-check gate, R6-037 revision arms and E21, R6-056 album checks and E12. Every feature is offline at 0 USD:
LLM steps run on the deterministic mock provider (R6-032) and on the replay arm of stored redacted Round 5
responses (R6-106); experiments run through the R6-002 runner calling only the studio CLI (R6-061).
Every cited work was verified on 2026-12-03 via the Crossref, arXiv or DataCite API or is in docs/lab/paper/lit/*.json.
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X, SEEDS, PROVIDER, REPLAY

PH.update({
    "O": "Round 6 autonomous production loop",
    "P": "Round 6 long-form and album coherence",
})
THEMES.update({
    "T18": "Autonomous song production loop with guards",
    "T19": "Long-form and album coherence instruments",
})

th("T18", "C06-R1, C06-R2, C06-R3, C06-R4, C02-R4, C05-R1, C12-R4, C13-R3, C14-R2, C14-R3, C20-R2, C20-R4, C09-R3",
   "A bounded autonomous loop (plan, realise, check, locate fault, repair, select, stop) on a draft branch satisfies "
   "more checked brief constraints than one-shot best-of-N at matched compute (E29), and a preregistered stop rule "
   "(target reached, or patience 2, or 8 iterations, or budget) keeps final satisfaction within 0.05 of running to the "
   "ceiling while spending less (E30).",
   "E29: the loop does not beat matched best-of-N (Wilcoxon p >= 0.05 or the Hodges-Lehmann CI includes 0). E30: the "
   "one-sided 95% lower bound of (default rule minus fixed-8) is below -0.05, or some constraint family reaches first "
   "satisfaction after iteration 3 in at least 20% of runs (so the fixed bound of 3 rounds is wrong).",
   "One-shot best-of-N with the same check and the same evaluation and call budget; single pass (N=1) as floor; "
   "ablations: loop with in-place resampling instead of located repair, loop with greedy single-best selection instead "
   "of the diversity archive; stop rules fixed-k (1, 2, 3, 4, 8), patience (1, 2, 3) x margin (0, 0.01), hindsight "
   "oracle stop.",
   OFF + "; mock and replay arms only",
   "Autonomous mode (MG-369) today enforces limits and staging but has no check-driven loop, no stop rule beyond "
   "calls, time and cost, no decision log per step and no anytime record; the paper's C06 bound on rounds is assumed, "
   "not measured, and resampling is the baseline the literature says to beat.",
   "Support: C06 may say the bounded loop with located repair satisfied more checked (diagnostic) constraints than "
   "matched resampling offline, and cite the measured round curve per constraint family. Null: C06 keeps "
   "'resampling is a competitive baseline' and reports the tie with its MDE. Contrary: C06 says matched best-of-N "
   "was better in MidiGenesis and the autonomous default is changed to best-of-N.")

th("T19", "C18-R1, C18-R2, C18-R3, C18-R4, C17-R3, C02-R2, C19-R2",
   "An album loop that tracks bible motifs across songs, plans key and tempo relations and song-to-song seams, "
   "sequences by those relations and guards near-duplicates raises held-out cross-track motif links over a shared "
   "bible alone without lowering within-album diversity (E31), and its near-duplicate guard finds planted "
   "near-copies while sparing intended motif reuse (E32).",
   "E31: link rate over chance (all-voices detector, not the one the loop optimises) not higher than the shared-bible "
   "arm (p >= 0.05), or within-album diversity fails non-inferiority (margin 0.05) against independent songs. E32: "
   "Wilson lower bound of recall on planted near-duplicates below 0.8, or the false-flag upper bound on intended "
   "motif reuse above 0.1.",
   "Shared bible with independently realised songs sequenced by classic-v1 (the E12 shared arm); independent songs; "
   "album-loop songs in all 720 orders (exact permutation baseline for 6 tracks); guard off vs on; current top-line "
   "6-gram screen and whole-track fingerprint Jaccard as comparison detectors.",
   OFF,
   "The album layer (MG-629/630) declares palette, motifs and an arc, R6-056 checks them, and E12 compares a bible "
   "with independent songs; nothing plans song-to-song relations, tracks developed motif use per song, sequences "
   "against a relation plan, or guards near-duplicates while exempting intended reuse, so C18-R2..R4 stay "
   "untestable as a production practice.",
   "Support: C18 may cite offline album coherence gains with a measured diversity floor and a calibrated duplication "
   "guard. Null: C18 says declared and checked, coherence effect not shown at n=12 albums. Contrary: the loop "
   "homogenises or links less; C18 reports it and the album loop stays opt-in.")

AUTO_PREDS = [R + "061", R + "032"]
MOCKQ = ("Provider calls?", "None live: the deterministic mock provider (R6-032, label mock) and the replay arm of "
         "stored redacted Round 5 responses (R6-106, label replay), 0 USD, zero outbound connections; neither is "
         "reported as a model result; a paid or live-local arm is an optional extension (not part of pass; needs a "
         "new owner cap).")
QTFREE = ("Qt-free: orchestration and composer are mg_core modules (src/CMakeLists.txt MG_CORE_MODULES), linked by the "
          "CLI without Qt; the GUI only reads the records through existing panels; new .cpp files are picked up by the "
          "module glob after re-running `cmake --preset`.")

# ---------------------------------------------------------------- O autonomous production loop
F(91, "Autonomous production loop controller", "O", AUTO_PREDS + [R + "007", R + "017", R + "037"], "T18", "build",
  "offline", ["C06-R2", "C06-R4", "C02-R4", "C04-R3"], [],
  ["src/orchestration/autonomy_loop.cpp", "include/midigenesis/orchestration/autonomy_loop.h",
   "tests/r6/autonomy/loop/", "tests/r6/autonomy/scripts/"],
  "A check-driven loop on top of autonomous mode (MG-369, src/orchestration/autonomous_mode.cpp): plan (offline "
  "parser, mock or replay plan) -> realise (MGL compile and engines) -> check (R6-007 adherence fields plus R6-012 "
  "recurrence ceiling and R6-014 seam diagnostics) -> locate the worst failed check (R6-094) -> repair (R6-037 located "
  "repair; resample only when the loop runs in the resample ablation) -> select (R6-095) -> stop (R6-092). Every "
  "iteration works on the session's draft branch, asks `AutonomousMode::admit` before any provider request, re-checks "
  "every previously satisfied constraint through R6-017 before staging, honours locks and exclusions, and never calls "
  "`promote`. Ships authored mock scripts (good plan, refusal, malformed MGL, repair that breaks a satisfied "
  "constraint, regressing repair) under tests/r6/autonomy/scripts/",
  ["core.r6_auto_loop", "core.r6_auto_loop_draft_only", "core.r6_auto_loop_recheck", "core.r6_auto_loop_mock_scripts"],
  "On each authored mock script the loop ends in the documented state with the documented step sequence; no "
  "accepted-main revision changes during a run (main revision hash equal before and after); a repair that breaks a "
  "satisfied constraint is refused by the re-check and logged; two runs with the same seed give byte-identical "
  "draft revisions and decision logs",
  ["tests/r6/autonomy/loop/ ctest logs", ".autonomy/evidence/<MG>/auto-loop-transcripts.jsonl"],
  "Behaviour: autonomous mode becomes a bounded check-repair-select loop whose check is the brief constraint set "
  "(not the song's own median, C06-R4), whose accepted state is guarded by a full re-check (C06-R2), and which never "
  "touches accepted main. Basis: Madaan et al. 2023, doi:10.48550/arXiv.2303.17651 (iterative refinement with "
  "feedback); Huang et al. 2023, doi:10.48550/arXiv.2310.01798 (self-correction without external feedback does not "
  "help, so the loop's check is an external deterministic one).",
  "A run changes accepted main, stages a revision that fails a previously satisfied constraint, or two same-seed runs "
  "differ.",
  "Authored mock scripts in tests/r6/autonomy/scripts/; " + FIX + ".",
  [("Which check drives the loop?", "The R6-007 brief fields (tempo, metre, realised key, length, sections, chord "
    "fit) as hard constraints, then R6-012 and R6-014 diagnostics as guards; the MG-216 typicality findings are "
    "reported, not optimised."),
   ("Repair source?", "R6-037 located repair for the located fault; the deterministic revision specialist "
    "(src/orchestration/revision_specialist.cpp) for engine faults; mock or replay for plan faults."),
   ("Where do results go?", "Draft branch of the autonomous session only, staged with checkpoints by the existing "
    "MG-368 rules; main changes only by the person's explicit promotion."),
   MOCKQ,
   ("Relation to critique_iteration (MG-219)?", "Reuse its round record and rollback; the new loop adds brief-level "
    "checks, located repair and selection around it, and leaves MG-219 behaviour unchanged.")],
  "New `mg::orch::AutonomyLoop` composing AutonomousMode, the R6-017 re-check gate, R6-037 revision arms, R6-094 "
  "locator, R6-095 selector and R6-092 stop policy through narrow interfaces so the experiments can swap arms. " + QTFREE)

F(92, "Stop rules and anytime-quality curve", "O", [R + "091"], "T18", "build", "offline",
  ["C06-R3", "C12-R4", "C20-R4"], [],
  ["src/orchestration/autonomy_stop.cpp", "include/midigenesis/orchestration/autonomy_stop.h",
   "tests/r6/autonomy/stop/"],
  "Explicit, recorded stop rules evaluated after every iteration in a fixed order: target reached (all hard "
  "constraints satisfied), budget (requests, seconds, cost from AutonomyLimits plus an evaluation budget counted in "
  "realise-and-check evaluations), no-improvement patience (p iterations without the lexicographic objective rising "
  "by margin m), maximum iterations, cancellation; each stop names its rule. Every iteration appends an anytime "
  "record: evaluations, provider calls, tokens (mock and replay counted, priced at 0), wall time, best-so-far "
  "satisfied-constraint count and per-family satisfaction, so a run yields a best-so-far curve against compute",
  ["core.r6_auto_stop_rules", "core.r6_auto_anytime_curve"],
  "Each rule stops a scripted run at the predicted iteration and records its name; the best-so-far curve is "
  "monotone non-decreasing and its last point equals the selected candidate; a completed run is checked against "
  "state (the selected revision re-checked), not only against a stop reason",
  ["tests/r6/autonomy/stop/ ctest logs", "anytime curve JSON for each scripted run"],
  "Behaviour: the loop stops for a stated reason and records quality against compute at every step (anytime "
  "record), so the round bound can be measured rather than assumed (C06-R3) and completion is checked against state "
  "(C12-R4). Basis: Hansen and Zilberstein 1996, doi:10.1145/242587.242593 (monitoring anytime algorithms); Horvitz "
  "and Zilberstein 2001, doi:10.1016/S0004-3702(01)00051-0; Prechelt 1998, doi:10.1007/3-540-49430-8_3 (patience "
  "stopping criteria).",
  "A run stops without a named rule, the curve decreases, or the final point differs from the selected candidate.",
  "Scripted loops from R6-091 with known improvement sequences.",
  [("Defaults?", "Target reached, or patience 2 with margin 0.01, or 8 iterations, or the budget; frozen before E30."),
   ("Objective for patience?", "Lexicographic: satisfied hard constraints, then guard violations (fewer is better), "
    "then the R6-010 Chebyshev score; a tie is no improvement."),
   ("Compute unit?", "One evaluation = one full realise plus check; provider calls and tokens recorded separately; "
    "mock and replay cost 0 USD and are labelled."),
   ("Where are curves stored?", "In the decision log (R6-093) and as `auto curve --json` output (R6-096).")],
  "Pure policy object `mg::orch::StopPolicy` plus `AnytimeRecord`; no clock reads except through the injected "
  "AutonomousMode clock for testability. " + QTFREE)

F(93, "Decision log and promotion guard", "O", [R + "091", R + "025"], "T18", "build", "offline",
  ["C20-R4", "C09-R3", "C07-R3"], [],
  ["src/orchestration/autonomy_log.cpp", "include/midigenesis/orchestration/autonomy_log.h",
   "docs/round6/contracts/autonomy-decision-log.md", "tests/r6/autonomy/log/"],
  "Every loop step writes one record (schema mg.auto.decision/1) to the workspace before its effect is shown: step "
  "kind, iteration, input and output revision hashes, check results per field, located fault, action and its "
  "arguments, candidates considered with selection reason, stop evaluation, provider label (offline, mock, replay) and "
  "budget used; records are append-only, hash-chained and survive a kill (R6-026 style). The log never holds raw "
  "transcripts or credentials. A guard proves the loop cannot promote: promotion is reachable only through the "
  "person's explicit `promote` (R6-025), and any promote attempted by loop code returns `orch.auto.promotion_refused` "
  "and is logged",
  ["core.r6_auto_decision_log", "core.r6_auto_never_promotes", "core.r6_auto_log_chain"],
  "Each scripted run yields one record per step in order with an intact hash chain; a replayed log reproduces the "
  "draft revisions; a planted loop-side promote call is refused and logged; no record contains a planted secret",
  ["tests/r6/autonomy/log/ ctest logs", "docs/round6/contracts/autonomy-decision-log.md"],
  "Behaviour: every autonomous decision is inspectable and replayable (C20-R4), and promotion stays a person's act "
  "(C09-R3, C07-R3). Basis: Cemri et al. 2025, doi:10.48550/arXiv.2503.13657 (failures of multi-agent LLM systems "
  "are diagnosed from execution traces, which requires complete step records).",
  "A step without a record, a broken chain, a reproduced revision that differs, or any loop-initiated promotion.",
  "R6-091 scripted runs; a planted secret string in a mock reply.",
  [("Storage?", "Workspace event records (MG-340 journal style) in the project directory, excluded from nothing; "
    "raw transcripts stay opt-in and outside the log."),
   ("Size limit?", "Per record at most 64 KiB; large candidate data referenced by revision hash, not copied."),
   ("Promotion by the CLI?", "Only `promote` with explicit session and rationale (R6-025); `auto run` has no promote "
    "flag.")],
  "`mg::orch::DecisionLog` writing through the workspace store; the guard is a capability check in AutonomyLoop "
  "plus a static test that the loop translation unit does not reference AutonomousMode::promote. " + QTFREE)

F(94, "Fault locator and failure taxonomy", "O", [R + "091"], "T18", "build", "offline",
  ["C05-R1", "C06-R1", "C12-R4"], [],
  ["src/orchestration/autonomy_faults.cpp", "include/midigenesis/orchestration/autonomy_faults.h",
   "docs/round6/contracts/autonomy-failure-taxonomy.md", "tests/r6/autonomy/faults/"],
  "A frozen failure taxonomy with stable codes in two families. Musical-check faults: tempo/metre, key (realised), "
  "length, section count or order, chord fit, register collision, recurrence over ceiling (R6-012), seam (R6-014), "
  "palette and duplicate (album, R6-099..R6-102). Process faults: provider refusal, malformed reply, lint failure, "
  "timeout, budget stop, lock refusal, stale revision, no candidate, re-check refusal. The locator maps each failed "
  "check to a location (track, section, bar range, or album seam) and a repair target; every fault in the decision "
  "log carries its code, and `auto faults --json` reports counts per code per run",
  ["core.r6_auto_fault_locator", "core.r6_auto_failure_taxonomy"],
  "Each planted musical fault from R6-018 and each process fault from the mock scripts is located to the planted "
  "place and code (exact match on the answer key); unknown failures get code `unclassified` and are counted, never "
  "dropped",
  ["tests/r6/autonomy/faults/ ctest logs", "docs/round6/contracts/autonomy-failure-taxonomy.md"],
  "Behaviour: the loop repairs a located fault rather than regenerating blindly, and every failure is counted by "
  "type (C05-R1, C06-R1, C12-R4). Basis: Tyen et al. 2024, doi:10.18653/v1/2024.findings-acl.826 (correction "
  "succeeds when the error location is given); Cemri et al. 2025, doi:10.48550/arXiv.2503.13657 (failure taxonomy "
  "for multi-agent LLM systems).",
  "A planted fault is located to the wrong place or code, or a failure is dropped from the counts.",
  "R6-018 planted transforms and R6-036 seeded faults; R6-091 mock scripts.",
  [("Taxonomy frozen when?", "Before E29; later codes are additions with a version bump, never renames."),
   ("Several failed checks?", "Locate all; repair the highest in the lexicographic order (hard constraint first, "
    "earliest bar first); the rest stay logged."),
   ("Relation to R6-036?", "R6-036 scores diagnosis arms; this locator is the product component the loop uses and "
    "is scored on the same answer keys.")],
  "`mg::orch::FaultLocator` over adherence and metric results; no provider use. " + QTFREE)

F(95, "Diversity-preserving candidate selection", "O", [R + "091", R + "010"], "T18", "build", "offline",
  ["C14-R3", "C14-R2", "C13-R3"], [],
  ["src/orchestration/autonomy_select.cpp", "include/midigenesis/orchestration/autonomy_select.h",
   "tests/r6/autonomy/select/"],
  "Selection keeps a small archive (default 4) of candidates that are both feasible-first and musically distinct "
  "instead of one greedy best: candidates are ordered by satisfied hard constraints, then admitted by maximal "
  "marginal relevance with musical distance from invariant fingerprints (src/analysis/diversity.cpp Jaccard, all "
  "voices via R6-019) rather than RMS distance in objective space; the loop repairs from the archive's best and keeps "
  "the others as fallbacks; a guard rejects candidates whose recurrence rises past the ceiling (R6-012) so search "
  "cannot buy satisfaction by looping material",
  ["core.r6_auto_select_archive", "core.r6_auto_select_guard"],
  "On constructed pools the archive holds distinct candidates (pairwise Jaccard below the stated threshold) and "
  "always includes the best feasible one; a planted exploit candidate (constraints met by verbatim looping) is "
  "rejected by the guard; greedy mode is a flag for the E29 ablation",
  ["tests/r6/autonomy/select/ ctest logs"],
  "Behaviour: selection preserves distinct alternatives by musical similarity (C14-R3) without trading away hard "
  "constraints, and cannot exploit recurrence (C13-R3). Basis: Carbonell and Goldstein 1998, "
  "doi:10.1145/290941.291025 (maximal marginal relevance); Mouret and Clune 2015, doi:10.48550/arXiv.1504.04909 "
  "(one elite per niche); Lehman and Stanley 2011, doi:10.1162/EVCO_a_00025.",
  "The archive drops the best feasible candidate, keeps near-identical candidates, or selects the planted exploit.",
  "Constructed candidate pools from R6-004 songs with planted near-identical and looping candidates.",
  [("Archive size and lambda?", "4 candidates, MMR lambda 0.7, Jaccard threshold 0.6; frozen before E29."),
   ("Unknown metric values?", "R6-010 unknown policy (incomparable by default); never imputed as 0."),
   ("Relation to variant_ranking (MG-506)?", "Reuses its MMR idea on the loop's pools; the GUI ranking is "
    "unchanged.")],
  "`mg::orch::ArchiveSelector`; distance from mg_core analysis fingerprints. " + QTFREE)

F(96, "Studio CLI for autonomous runs", "O", [R + "061", R + "092", R + "093", R + "094", R + "095"], "T18", "build",
  "offline", ["C20-R2", "C20-R4"], [],
  ["src/orchestration/autonomy_cli.cpp", "docs/round6/contracts/auto-cli.md", "tests/r6/autonomy/cli/"],
  "Headless commands through the R6-061 command table (one-line registry append): `auto run --brief <json> "
  "--provider offline|mock|replay --budget <json> --stop <json> --arm loop|best-of-n|single|resample|greedy "
  "--seed N`, `auto status`, `auto log`, `auto curve`, `auto faults`, `auto stop`; JSON in and out, stable exit codes "
  "(0 stopped by rule, 2 refused input, 3 budget stop, 4 cancelled, 5 internal error), batch mode reading a JSON-lines "
  "script; no command promotes; arms used by E29/E30 are flags of the same command so the runner calls only the CLI",
  ["cli.r6_auto_run", "cli.r6_auto_exit_codes", "cli.r6_auto_batch", "cli.r6_auto_no_promote"],
  "Every listed command returns schema-valid JSON on the scripted runs; exit codes match the contract; a batch "
  "script of 10 runs reproduces byte-identical outputs on rerun; zero outbound connections (R6-048 canary harness "
  "where available); no command or flag promotes",
  ["tests/r6/autonomy/cli/ transcripts", "docs/round6/contracts/auto-cli.md"],
  "Behaviour: a Claude Code session can script and execute autonomous runs and their experiments headless with "
  "JSON in and out through one fixed interface (C20-R2), with the decision log as the trail (C20-R4). Basis: owner "
  "requirement 4 for Round 6 (studio CLI) and inventory row C20-R2.",
  "A command needs the GUI, returns non-JSON, has an undocumented exit code, or can promote.",
  "R6-091 mock scripts; R6-004 briefs.",
  [("Which binary?", "The studio CLI chosen by R6-061; `auto` is a subcommand group there."),
   ("Replay input?", "R6-106 index ids; a missing stored response yields exit 2 with `missing_cell`, never a "
    "synthesised reply."),
   MOCKQ],
  "Thin CLI adapter over AutonomyLoop with JSON schemas in the contract; handler in mg_core orchestration, registered "
  "in the R6-061 table. " + QTFREE)

F(97, "E29 autonomous loop vs one-shot best-of-N at matched compute", "O",
  [R + "002", R + "004", R + "061", R + "096", R + "106"], "T18", "experiment", "offline",
  ["C06-R1", "C06-R3", "C06-R4", "C02-R4"], ["E29"],
  ["tests/r6/e29/", "docs/round6/results/E-29/"],
  "Run E29 through the R6-002 runner calling only `auto run` (R6-096): loop vs best-of-N vs single pass, with the "
  "resample and greedy ablations, on the offline-engine arm (analysed), the mock arm (pipeline check) and the replay "
  "arm (plan step from stored redacted Round 5 replies; cells without a stored reply are missing). A paid arm is an "
  "optional extension (not part of pass; needs a new owner cap)",
  ["research.r6_e29_mock", "research.r6_e29"],
  "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-29/result.md", "docs/round6/results/E-29/anytime-curves.json"],
  "See E29. Basis: Snell et al. 2024, doi:10.48550/arXiv.2408.03314 (best-of-N at matched test-time compute is the "
  "baseline to beat); Madaan et al. 2023, doi:10.48550/arXiv.2303.17651.",
  "See E29 null rule.",
  FIX + "; R6-106 replay index.",
  [("Budget?", "12 evaluations and at most 6 provider calls per song for every arm; recorded per run."),
   ("Relation to E21?", "E21 compares revision strategies on single failed-constraint cases; E29 compares whole "
    "autonomous runs from brief to stop and records anytime curves.")],
  "Experiment via the R6-002 runner calling only the studio CLI; replay provider from R6-106.")

F(98, "E30 stop-rule ablation and round curves", "O", [R + "002", R + "004", R + "061", R + "096", R + "106"], "T18",
  "experiment", "offline", ["C06-R3", "C12-R4", "C02-R4"], ["E30"],
  ["tests/r6/e30/", "docs/round6/results/E-30/"],
  "Run E30 through the R6-002 runner calling only `auto run`/`auto curve` (R6-096): full traces to the ceiling, stop "
  "rules applied to the frozen traces, a rerun census (offline mock and replay arms) confirming that truncated traces equal full reruns with the rule "
  "active; mock arm as pipeline check and replay arm for plan steps (missing cells counted). A paid arm is an "
  "optional extension (not part of pass; needs a new owner cap)",
  ["research.r6_e30_mock", "research.r6_e30"],
  "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-30/result.md", "docs/round6/results/E-30/round-curves.json"],
  "See E30. Basis: Hansen and Zilberstein 1996, doi:10.1145/242587.242593; Prechelt 1998, "
  "doi:10.1007/3-540-49430-8_3.",
  "See E30 null rule.",
  FIX + "; R6-106 replay index.",
  [("Why post hoc on traces?", "The loop is deterministic given seed and arm, so a stop rule only truncates the "
    "trace; the rerun census (10% of cells, offline) checks this and any mismatch is a deviation."),
   ("Current bound?", "kMaxWorkflowCritiqueRounds = 3 (include/midigenesis/orchestration/full_song_workflow.h) is the "
    "fixed-3 arm.")],
  "Experiment via the R6-002 runner calling only the studio CLI; replay provider from R6-106.")

# ---------------------------------------------------------------- P long-form and album coherence
F(99, "Album motif map with chance baseline", "P", [R + "016", R + "019", R + "056", R + "061"], "T19", "build",
  "offline", ["C18-R2", "C02-R2"], [],
  ["src/analysis/album_motif_map.cpp", "include/midigenesis/analysis/album_motif_map.h",
   "tests/r6/autonomy/album_motif/"],
  "Per album, a map of which bible motif occurs in which song, where (section, bar), in which voice and as which "
  "occurrence type (exact, transposed, inverted, retrograde, re-rhythmed, developed via R6-016), searched in all "
  "voices (R6-019) rather than the top line only; every coverage figure is reported next to a chance baseline: the "
  "hit rate of interval patterns of the same length drawn from the song's own interval distribution (seeded, 1,000 "
  "draws), so 'motif found' means above chance; exposed as `album motif-map --json` through the R6-061 table",
  ["core.r6_album_motif_map", "core.r6_album_motif_chance", "cli.r6_album_motif_map"],
  "Planted motif uses of each type in R6-004-derived albums are found with the right type and place; on songs that "
  "never used the motif the reported coverage stays within the chance band; output is byte-identical on rerun",
  ["tests/r6/autonomy/album_motif/ ctest logs", "golden motif-map JSON"],
  "Behaviour: transformed motif reuse across an album is located per song and voice and reported against chance, "
  "which is what C18-R2 needs before any coverage figure is cited. Basis: Dai, Zhang and Dannenberg 2020, "
  "doi:10.48550/arXiv.2010.07518 (repetition structure in popular music); Janssen, van Kranenburg and Volk 2015, "
  "doi:10.5281/zenodo.1418357 (symbolic similarity for melodic occurrences); Meredith 2023, "
  "doi:10.1007/978-3-031-34732-0_24.",
  "A planted occurrence is missed by type or place, or coverage on unrelated songs exceeds the chance band without "
  "being flagged.",
  "Albums assembled from R6-004 songs with planted motif uses (one per occurrence type) and motif-free controls.",
  [("Inputs?", "Compositions and motif note lists, not composer types, so analysis stays below composer in mg_core."),
   ("Minimum motif length?", "3 pitched notes as in album_metrics (kMinMotifNotes); shorter motifs are reported as "
    "not searchable."),
   ("Relation to album_metrics findMotif?", "findMotif stays as the MG-630 guard; the map adds voices, development "
    "types and the chance baseline and is the detector E31 holds out.")],
  "`mg::analysis::albumMotifMap` built on the R6-016 and R6-019 detectors; pure functions. " + QTFREE)

F(100, "Song-to-song key, tempo and seam relations", "P", [R + "007", R + "014", R + "056", R + "061"], "T19", "build",
  "offline", ["C18-R3", "C17-R3"], [],
  ["src/analysis/album_relations.cpp", "include/midigenesis/analysis/album_relations.h",
   "src/composer/autonomous_album_plan.cpp", "include/midigenesis/composer/autonomous_album_plan.h",
   "tests/r6/autonomy/album_relations/"],
  "An album relation plan (schema mg.album.relations/1, stored beside the bible): for each adjacent pair a key "
  "relation (same, relative, dominant or subdominant, step, free), a tempo relation (ratio band, half or double "
  "time, free) and seam bands; checks use the realised key estimate (R6-007, notes not the declared field) and "
  "realised tempo; song-to-song seam metrics compare the last bars of song i with the first bars of song i+1 "
  "(key distance on the circle of fifths and a profile distance, tempo ratio, density step, register jump, final "
  "cadence) reusing the R6-014 seam metrics at album scale; exposed as `album relations --json`",
  ["core.r6_album_relations", "core.r6_album_seams", "cli.r6_album_relations"],
  "Planted relation violations (wrong key relation, tempo jump outside band, register leap at a seam) are reported "
  "on the right pair and field; a plan with `free` everywhere reports measurements without pass/fail",
  ["tests/r6/autonomy/album_relations/ ctest logs", "golden relations JSON"],
  "Behaviour: song-to-song relations become declared, realised-checked album fields rather than an implicit "
  "template (C18-R3), and album seams become measurable like section seams (C17-R3). Basis: Krumhansl and Kessler "
  "1982, doi:10.1037/0033-295X.89.4.334 (key distance); Kell and Tzanetakis 2013, doi:10.5281/zenodo.1415653 (key "
  "and tempo in track ordering); Bittner et al. 2017, doi:10.5281/zenodo.1417027 (playlist sequencing and "
  "transitions).",
  "A planted relation violation is not reported on its pair, or a check reads the declared key instead of the notes.",
  "Albums from R6-004 songs with planted key, tempo and seam violations.",
  [("Default plan?", "All relations `free` (measure only); the person or the album loop declares relations."),
   ("Seam window?", "Last 4 bars and first 4 bars; documented and frozen before E31."),
   ("Metric status?", "All album seam metrics recorded as `unchecked` diagnostics in R6-006.")],
  "Analysis functions in src/analysis (Qt-free, below composer); the plan record and its validation in "
  "src/composer/autonomous_album_plan.cpp. " + QTFREE)

F(101, "Album sequencing with relation objectives and exact permutation baseline", "P", [R + "100", R + "056"], "T19",
  "build", "offline", ["C18-R3"], [],
  ["src/analysis/album_sequence.cpp", "include/midigenesis/analysis/album_sequence.h",
   "tests/r6/autonomy/album_sequence/"],
  "A sequencer that orders tracks by the relation plan and seam bands under a chosen R6-056 order profile (or none), "
  "and reports the chosen order's objective percentile among all n! orders (exact enumeration for n <= 8, seeded "
  "sampling of 100,000 orders above) together with multi-feature arc curves (energy, tempo, density, register) "
  "across the order; exposed as `album sequence --json`",
  ["core.r6_album_sequence", "core.r6_album_sequence_exact_null", "cli.r6_album_sequence"],
  "On constructed albums with a known best order the sequencer finds it; the exact null for 6 tracks enumerates 720 "
  "orders and the percentile is reproducible; with profile `none` only seam and relation objectives act",
  ["tests/r6/autonomy/album_sequence/ ctest logs"],
  "Behaviour: an album order is chosen by declared relations and shown against every alternative order, so a "
  "'good order' claim has a chance baseline (C18-R3). Basis: Neto et al. 2023, doi:10.1080/09298215.2024.2423610 "
  "(statistical regularities in album sequencing); Neto et al. 2025, doi:10.1371/journal.pone.0316963 (feature arcs "
  "in track sequences); Bittner et al. 2017, doi:10.5281/zenodo.1417027.",
  "The sequencer misses a known best order, or the percentile is not reproducible.",
  "Constructed albums with known optimal orders; R6-004 album fixtures.",
  [("Relation to R6-056?", "R6-056 owns the order profiles and the shuffle baseline for the arc check; this feature "
    "adds relation and seam objectives, the exact enumeration and multi-feature curves, and calls R6-056 profiles."),
   ("Tie-break?", "Lexicographic on violations, then seam objective, then input order; deterministic."),
   ("Large albums?", "Above 8 tracks a seeded sample (seed 20261203) is used and labelled as sampled.")],
  "Pure analysis functions; profiles read from the R6-056 album code through its public header. " + QTFREE)

F(102, "Album near-duplicate guard with intended-reuse exemption", "P", [R + "019", R + "099", R + "056", R + "061"],
  "T19", "build", "offline", ["C18-R4", "C19-R2"], [],
  ["src/analysis/album_duplicates.cpp", "include/midigenesis/analysis/album_duplicates.h",
   "tests/r6/autonomy/album_duplicates/"],
  "Pairwise and section-level near-duplicate detection across an album in several representations: all-voice "
  "transposition-invariant interval n-grams, rhythm-invariant contour n-grams and onset-pattern shingles, combined "
  "by resemblance and containment (so a copied section inside a longer song is caught); occurrences of bible motifs "
  "located by R6-099 are masked before comparison so intended reuse is not counted; the report names detector, "
  "representation, threshold and masked spans; exposed as `album duplicates --json` and usable as a selection guard",
  ["core.r6_album_dup_guard", "core.r6_album_dup_mask", "cli.r6_album_duplicates"],
  "Planted transposed, re-rhythmed, re-voiced and section-transplanted copies are flagged on the right pair and "
  "span; songs sharing only bible motifs are not flagged; threshold and detector appear in every report",
  ["tests/r6/autonomy/album_duplicates/ ctest logs"],
  "Behaviour: an album cannot silently contain near-copies, while its declared motif reuse stays allowed (C18-R4); "
  "inner-voice and re-rhythmed borrowings that pass the top-line screen are covered (C19-R2). Basis: Broder 1997, "
  "doi:10.1109/SEQUEN.1997.666900 (resemblance and containment); Yin et al. 2022, doi:10.1007/s42979-022-01220-y "
  "(originality report for music generation); Choi et al. 2025, doi:10.5281/zenodo.17811316 (de-duplication of "
  "symbolic music).",
  "A planted near-copy is missed, or a pair sharing only bible motifs is flagged.",
  "R6-018 planted transforms on R6-004 songs; bible-motif-only pairs.",
  [("Threshold?", "Provisional default in code; the frozen value comes from the E32 calibration split and is "
    "recorded as a versioned change."),
   ("Relation to R6-056 and R6-008?", "R6-056 adds a whole-track screen to album check; R6-008 is the reference "
    "screen; this guard adds representations, section containment and the motif mask and is the one the album loop "
    "uses."),
   ("Exact or estimated Jaccard?", "Exact set Jaccard and containment (albums are small); no sketching.")],
  "Pure analysis functions reusing src/analysis/diversity.cpp fingerprints where they apply. " + QTFREE)

F(103, "Autonomous album production loop", "P",
  [R + "091", R + "092", R + "093", R + "095", R + "099", R + "100", R + "101", R + "102"], "T19", "build", "offline",
  ["C18-R1", "C18-R2", "C18-R3", "C18-R4"], [],
  ["src/composer/autonomous_album.cpp", "include/midigenesis/composer/autonomous_album.h",
   "tests/r6/autonomy/album/"],
  "Album-level loop on a draft branch: run the R6-091 song loop per track with the bible and relation plan as "
  "context, then album checks (motif map coverage over chance, relations and seams, R6-056 palette and harmonic "
  "signature, near-duplicate guard, sequencing percentile); locate each album fault to one track or one seam and "
  "repair only that track (other tracks locked), re-check every album constraint that held before, and stop by the "
  "R6-092 rules applied at album level (album budget split per track, recorded); one decision log per album; no "
  "promotion; exposed as `auto album --json` through R6-096",
  ["core.r6_auto_album_loop", "core.r6_auto_album_locality", "cli.r6_auto_album"],
  "On mock-scripted albums the loop repairs a planted seam or duplicate fault by changing only the located track; "
  "album constraints that held stay held; the run is byte-identical on rerun and never promotes",
  ["tests/r6/autonomy/album/ ctest logs", "album decision log samples"],
  "Behaviour: album palette, transformed motif reuse, order and duplication become constraints that an autonomous "
  "run satisfies and checks, not only declares (C18-R1..R4). Basis: Self-Refine applied at album scale (Madaan et "
  "al. 2023, doi:10.48550/arXiv.2303.17651) with album checks from Neto et al. 2025, doi:10.1371/journal.pone.0316963 "
  "and Bittner et al. 2017, doi:10.5281/zenodo.1417027.",
  "A repair changes an unlocated track, an album constraint that held is broken, or the loop promotes.",
  "Album briefs from R6-004 (as E12); R6-091 mock scripts.",
  [("Order of work?", "Tracks in plan order, then album checks, then repairs; at most 3 album passes by default."),
   ("Palette check?", "Calls the R6-056 palette check; this feature does not reimplement it."),
   MOCKQ],
  "`mg::composer::AutonomousAlbum` composing the song loop and the album analysis functions; album store access "
  "through the existing src/workspace album code. " + QTFREE)

F(104, "E31 album coherence: album loop vs shared bible vs independent songs", "P",
  [R + "002", R + "004", R + "061", R + "103", R + "096"], "T19", "experiment", "offline",
  ["C18-R1", "C18-R2", "C18-R3", "C18-R4"], ["E31"],
  ["tests/r6/e31/", "docs/round6/results/E-31/"],
  "Run E31 through the R6-002 runner calling only the studio CLI (`auto album`, `album motif-map`, `album "
  "relations`, `album sequence`, `album duplicates`): album loop vs shared bible (E12 shared arm) vs independent "
  "songs, plus all orders of the album-loop songs as sequence baseline; offline engines, mock plan arm as pipeline "
  "check",
  ["research.r6_e31"],
  "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-31/result.md"],
  "See E31. Basis: Neto et al. 2025, doi:10.1371/journal.pone.0316963; Tevet and Berant 2021, "
  "doi:10.18653/v1/2021.eacl-main.25 (diversity must be measured alongside quality proxies).",
  "See E31 null rule.",
  "Album briefs from R6-004 (12 briefs as in E12).",
  [("Relation to E12?", "E12 compares a shared bible with independent songs on the MG-630 detector; E31 adds the "
    "album loop arm, a held-out all-voices detector and a diversity floor, and reports both regardless of E12.")],
  "Experiment via the R6-002 runner calling only the studio CLI.")

F(105, "E32 near-duplicate guard calibration and album duplicate rate", "P",
  [R + "002", R + "004", R + "018", R + "061", R + "102", R + "103"], "T19", "experiment", "offline",
  ["C18-R4", "C19-R2", "C18-R2"], ["E32"],
  ["tests/r6/e32/", "docs/round6/results/E-32/"],
  "Run E32 through the R6-002 runner calling only the studio CLI: calibrate the R6-102 threshold on one split of "
  "planted near-duplicates and intended-reuse pairs, freeze it, measure recall and false flags on the other split, "
  "then count near-duplicate pairs in album-loop runs with the guard off and on",
  ["research.r6_e32"],
  "Registered analysis ran; result recorded with manifest",
  ["docs/round6/results/E-32/result.md"],
  "See E32. Basis: Broder 1997, doi:10.1109/SEQUEN.1997.666900; Yin et al. 2022, doi:10.1007/s42979-022-01220-y.",
  "See E32 null rule.",
  "R6-018 planted transforms on R6-004 songs; E31 album-loop seeds.",
  [("Split?", "By song, 12 calibration and 12 test songs, fixed by the seed list before the run.")],
  "Experiment via the R6-002 runner calling only the studio CLI.")

# ---------------------------------------------------------------- experiments
AUTO_SEEDS = SEEDS + " " + PROVIDER

X(29, "Autonomous loop vs one-shot best-of-N at matched compute",
  "Does the bounded autonomous loop (check, locate, repair, select, stop) satisfy more checked brief constraints than "
  "one-shot best-of-N with the same check at the same evaluation and call budget?",
  ["C06-R1", "C06-R3", "C06-R4", "C02-R4"], ["R6-097"],
  "Arms (each with budget 12 evaluations and at most 6 provider calls per song): L full loop (R6-091 with R6-094 "
  "locator, R6-037 located repair, R6-095 archive, R6-092 default stop); O one-shot best-of-12 (12 independent "
  "realisations, same check, same lexicographic selection; baseline); S single pass (floor); ablations R (loop with "
  "in-place resampling instead of located repair) and G (loop with greedy single-best selection). Provider arms: "
  "offline engines (analysed; plan from the frozen MGL briefs), mock (pipeline check, not analysed), replay (plan "
  "step from stored redacted Round 5 plan replies; analysed descriptively). " + REPLAY,
  "24 briefs x 5 seeds per arm; unit = brief (share of seeds fully satisfied); paired by brief. With n=24 the "
  "Wilcoxon signed-rank test has about 0.8 power for a standardised paired effect of 0.6 at alpha 0.05 (one primary "
  "contrast); the MDE at the achieved n is reported.",
  "Brief-level full-satisfaction rate (all R6-007 hard fields: tempo, metre, realised key, length, sections, chord "
  "fit hold at stop), offline-engine arm, L minus O.",
  "Normalised area under the best-so-far satisfaction curve vs evaluations (anytime AUC); evaluations to first full "
  "satisfaction; L vs R (value of location); L vs G (value of the diversity archive); L vs S; held-out guards not in "
  "the objective (R6-012 recurrence-ceiling violations, R6-014 seam metrics) as exploitation checks; failure counts "
  "per R6-094 code; replay-arm rates with Wilson intervals and achieved n.",
  "Wilcoxon signed-rank on paired brief rates, Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed "
  "20261203, briefs resampled); secondaries Holm within the entry; replay arm descriptive.",
  "Fixed n; every brief x seed x arm cell runs once; no interim looks.", "offline",
  "L does not exceed O: Wilcoxon p >= 0.05 or the Hodges-Lehmann CI includes 0.",
  "C06 may say the bounded loop with located repair satisfied more checked (diagnostic) brief constraints than "
  "matched best-of-N offline, with the anytime curve; quality stays untested.",
  "C06 keeps 'resampling is a competitive baseline' and reports the tie with its MDE; the loop stays opt-in.",
  "O beats L: the paper says matched best-of-N was better in MidiGenesis; the autonomous default becomes best-of-N "
  "(engineering note) and C06 is narrowed.",
  seeds=AUTO_SEEDS)

X(30, "Stop-rule ablation and round curves per constraint family",
  "Does the preregistered stop rule keep final constraint satisfaction while spending less than running to the "
  "ceiling, and in which round does each constraint family first become satisfied?",
  ["C06-R3", "C12-R4", "C02-R4"], ["R6-098"],
  "Each brief x seed runs loop L once to the ceiling (8 iterations or 24 evaluations) with the full anytime trace. "
  "Stop rules applied to the frozen traces: fixed-k for k in 1, 2, 3 (current workflow bound), 4, 8 (baseline); "
  "patience 1, 2, 3 x margin 0, 0.01; target reached; preregistered default D (target reached, or patience 2 with "
  "margin 0.01, or 8 iterations, or budget); hindsight oracle (best iteration). An offline rerun census reruns 10% of cells "
  "with D active and requires decision logs identical to the truncated trace. Offline-engine arm analysed; mock as "
  "pipeline check; replay plan steps where stored. " + REPLAY,
  "24 briefs x 5 seeds; unit = brief; paired by brief across rules (same traces). Precision: bootstrap CI "
  "half-width for the D minus fixed-8 difference at most 0.05 expected with 120 traces; achieved half-width reported.",
  "Brief-level full-satisfaction rate of D minus fixed-8 (non-inferiority, margin -0.05).",
  "Evaluations saved by D vs fixed-8 (median ratio); regret vs the oracle; fixed-3 vs fixed-8; for each constraint "
  "family (tempo/metre, key, length/sections, chord fit, guards) the share of runs whose first satisfaction falls "
  "after iteration 3, with Wilson intervals; rerun-census identity rate.",
  "One-sided 95% percentile bootstrap lower bound (10,000, seed 20261203, briefs resampled) of the D minus fixed-8 "
  "difference compared with -0.05; secondaries Holm within the entry; round curves descriptive; census as in the "
  "conventions.",
  "Fixed n; traces computed once; no interim looks.", "offline",
  "Lower bound below -0.05 (D loses satisfaction); secondary falsifier for the fixed bound: any family with at least "
  "20% of first satisfactions after iteration 3 (Wilson lower bound above 0.2).",
  "C06 may cite measured round curves per constraint family and a stop rule that saves compute without measurable "
  "loss; the 3-round bound is replaced by the measured curve.",
  "C06 keeps the bound as assumed and reports the curves with their intervals.",
  "D loses satisfaction or a family keeps improving past round 3: C06 states the measured bound and the default "
  "stop rule changes.",
  seeds=AUTO_SEEDS)

X(31, "Album coherence: album loop vs shared bible vs independent songs",
  "Does the autonomous album loop raise held-out cross-track motif links above chance relative to a shared bible "
  "alone, without lowering within-album diversity, and is its chosen order better than other orders on the "
  "relation plan?",
  ["C18-R1", "C18-R2", "C18-R3", "C18-R4"], ["R6-104"],
  "Arms: A album loop (R6-103: bible, relation plan, seams, motif map, sequencing, duplicate guard); B shared bible "
  "with songs realised independently and sequenced by classic-v1 (the E12 shared arm, baseline); C independent songs "
  "without a bible sequenced by classic-v1; D all 720 orders of the arm-A songs (exact sequence baseline). Offline "
  "engines; mock plan arm as pipeline check only. The primary detector (R6-019 all-voices fingerprints) is held out: "
  "the loop optimises the R6-099 motif map, not it.",
  "12 album briefs x 3 seeds x 6 tracks per arm; unit = album brief (seed mean); paired by album brief. Exact "
  "Wilcoxon signed-rank with n=12 has about 0.8 power for a standardised paired effect near 0.9 at alpha 0.05; the "
  "MDE at the achieved n is reported.",
  "Held-out cross-track motif link rate minus its chance baseline (R6-099 chance procedure applied to the R6-019 "
  "detector), A minus B.",
  "A vs C on the primary; album-plan conformance (relations, seams within bands, R6-056 palette and harmonic "
  "signature, motif coverage over chance) for A, B and C; percentile of A's chosen order among all 720 orders; "
  "within-album diversity (mean pairwise fingerprint distance) A vs C as non-inferiority with margin 0.05; "
  "near-duplicate pairs per album (R6-102); evaluations used.",
  "Exact Wilcoxon signed-rank on paired album means, Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, "
  "seed 20261203, album briefs resampled); diversity non-inferiority by one-sided bootstrap lower bound; secondaries "
  "Holm within the entry.",
  "Fixed n; no interim looks.", "offline",
  "A not higher than B on the held-out link rate over chance (p >= 0.05 or CI includes 0), or A fails diversity "
  "non-inferiority against C.",
  "C18 may cite an offline album coherence gain on a held-out detector with a measured diversity floor and the "
  "order percentile; no listening or quality claim.",
  "C18 says album constraints are declared and checked, with no coherence effect shown at n=12 albums.",
  "A links less or homogenises: reported; the album loop stays opt-in and C18 states the trade-off.",
  seeds=SEEDS + " Offline engines only; the mock plan arm is a pipeline check, never reported as a model result; no "
  "provider call; zero outbound connections.")

X(32, "Near-duplicate guard calibration and album duplicate rate",
  "Does the album near-duplicate guard find planted near-copies (transposed, re-rhythmed, re-voiced, section "
  "transplanted) while sparing intended bible motif reuse, and does it lower the near-duplicate rate of autonomous "
  "albums?",
  ["C18-R4", "C19-R2", "C18-R2"], ["R6-105"],
  "Part 1 (calibration and test): positives are R6-018 planted copies of R6-004 songs in five types (exact, "
  "transposed, re-rhythmed, re-voiced into an inner part, one section transplanted into another song); negatives are "
  "intended-reuse pairs (independent songs sharing only bible motifs) and unrelated pairs. Threshold frozen on the "
  "calibration split (maximise recall subject to an intended-reuse false-flag rate at most 0.05). Comparison "
  "detectors: the current top-line 6-gram screen (threshold 0.35) and whole-track fingerprint Jaccard "
  "(src/analysis/diversity.cpp). Part 2: E31 arm-A albums rerun with the guard off vs on (same seeds) and arm C.",
  "Split by song: 12 calibration, 12 test songs; test set 12 x 5 = 60 planted positives and 60 intended-reuse "
  "negatives (Wilson half-width about 0.1 near 0.85); part 2: 12 album briefs x 3 seeds, unit = album brief, paired.",
  "Recall of the frozen guard on test-split planted near-duplicates (Wilson 95% lower bound).",
  "False-flag rate on intended-reuse pairs (Wilson upper bound); recall per transform type; recall of the two "
  "comparison detectors on the same positives (exact McNemar vs the guard); near-duplicate pairs per album guard on "
  "vs off (Wilcoxon signed-rank) and vs arm C.",
  "Wilson intervals for rates; exact McNemar for detector comparisons; Wilcoxon signed-rank with Hodges-Lehmann CI "
  "for part 2; Holm across secondaries.",
  "Fixed n; threshold frozen before the test split is read.", "offline",
  "Wilson lower bound of recall below 0.8, or the intended-reuse false-flag upper bound above 0.1.",
  "C18-R4 may cite a calibrated album duplication guard with stated recall and false-flag rate; C19-R2 may cite "
  "measured recall on re-rhythmed and inner-voice copies for this guard only.",
  "C18-R4 keeps 'a pass bounds duplication only' with the measured intervals; the guard stays a diagnostic.",
  "The guard misses planted types or flags intended reuse: the types are named in the paper and the guard is not "
  "used for selection.",
  seeds=SEEDS + " Offline only; no provider call; zero outbound connections.")
