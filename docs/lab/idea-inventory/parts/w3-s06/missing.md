# w3 slice 06: missing and partly done ideas

Pin f91f77541. Grouped by the workflow each idea affects.

## generate

- R-IDEA-10602 (missing, feature): Raise or derive the album-bible stage output limit: the current model truncates the album bible at 4096 output tokens (stop_reason max_tokens, bible held), so the album plan cannot be written. Why: Only post-experiments-sweep.md:25 (item 7) names it, waiting on a research and owner ruling; no MG id. src/ai/provider/structured.cpp:460 caps structured requests at min(cap, 4096); git grep for an album-bible limit in src/orchestration found no derived value.
- R-IDEA-10617 (partly done, research): Design rules for any tools-on versus tools-off song study: analyse every brief by the arm it was offered (not only runs that called a tool), report tool-call rate per arm and model, change only tool access, fix the turn budget, split rule-checkable outcomes (key, form, locks, ranges) from overall quality, and report Claude and local Qwen separately. Why: Lane O vs O-min tools-off pilot is ledgered (R-IDEA-7209, R-IDEA-7250); git grep for 'intention-to-treat|tools offered|tool-call rate' in docs/lab at f91f77541 finds only round7-research-design.md and archive files, no rule splitting rule-checkable from overall outcomes.

## hear

- R-IDEA-10614 (missing, feature): Two optional checks on the one listener: repeat 2 part-A pairs later with sides swapped to describe self-agreement, and add one synthetic deliberately broken excerpt to part B as a low anchor (excluded from counts) to show the garbage label is used. Why: git grep -i 'anchor' in src/cli/studio/studio_listen.cpp and src/analysis/listening at f91f77541: 0 hits; no repeat-pair option found.
- R-IDEA-10615 (missing, research): Open research questions for listening to generated MIDI: does a 45 s excerpt from the 30% point represent the whole song, how large is the louder-sounds-better bias at matched RMS, and how much does the General MIDI SoundFont renderer shape judgements of symbolic music. Why: No source or study found; related renderer note R-IDEA-7554 (partly done); start bar and section are now logged (studio_listen.cpp:267-292) so position can be described.
- R-IDEA-10616 (partly done, documentation): Add the listening-method sources (MUSHRA, BS.1116, BS.1770, small-panel critiques, pairwise choice, thin slices, order and AI-label effects, fatigue, ODAQ) to the source register before the paper cites them, each marked by how much was read. Why: docs/lab/paper/SOURCES.md at f91f77541 holds Wester 2015 and Shank 2023 (grep counts 2 and 3) but not Belfi 2018, Schellenberg 2012, Torcoli 2023, Varadhan 2025, Mantiuk 2012 or BS.1770.

## other: experiment analysis

- R-IDEA-10619 (partly done, tooling): A standard paired-binary analysis command for exploratory lane studies: keep each cell's last attempt that reached the model, class refused and capped cells apart from failures, give paired tables with method-10 intervals and the protocol's verdict rules, as one evidence command instead of a research Python file under docs/lab. Why: The script exists only as docs/lab/research-review-audit/agents-1210b/b31/paired_analysis.py (outside scripts/experiments); studio stats proportion (MG-900) gives intervals only; closeout reports RP-207 pending.

## other: experiment statistics

- R-IDEA-10611 (partly done, tooling): Statistics edge conventions written as contract and fixed together in product and stats.py: exact Wilson boundaries, binomial p at n = 0 is null with 'no trials', McNemar with no discordant pairs, TOST conventions, a rank-biserial field, and a guard for spearman_halfwidth near |rho| = 1. Why: 'no trials' at scripts/experiments/stats.py:1981 and src/analysis/stats/experiment_stats_proportion.cpp:107; exact Wilson boundaries implemented (R-IDEA-10134); no contract text found for the McNemar, TOST and spearman clamp items.

## other: key estimation checks

- R-IDEA-10610 (missing, research): Redesign the key-estimation entry (E52) with enough clusters for its registered method, as a candidate for a later study, while its registered not_run stays reported. Why: Backlog only (b22:47, owner question PB-F20); no RP or MG id found in docs/lab/paper/ledger.json at f91f77541.

## other: paper sources

- R-IDEA-10618 (partly done, documentation): Register the tool-use literature found (CSyMR, MCPGauge, cross-component interference, OSWorld-MCP, harness effects, Loop Copilot and others), narrow the C05 counterargument wording in light of CSyMR, and read ScoreSpeak in full. Why: CSyMR is in docs/lab/paper/evidence/literature/C05.json:87 and SOURCES.md; the other 11 arXiv ids have 0 hits in SOURCES.md at f91f77541; argument-nodes/C05.md:5 still says 'no study measures musical-tool diagnoses'.

## other: research records

- R-IDEA-10609 (missing, process): Record-keeping process: number deviation entries when they are appended (not when reserved), keep one amendment place per study, fix the wording of RC1 exploratory versus post-RC1 exploratory study, and use a shorter rulings format. Why: No rule found in docs/lab/paper/deviations.md headers or CLAUDE.md at f91f77541; RP-195 covers round wording only.

## other: run records

- R-IDEA-10607 (partly done, tooling): Make operator log lines trustworthy for outcome-blind readers: record the paid line that actually ran beside each entry (the concurrency text was copied unchanged across entries), keep result fields out of process lines, and verify bundles against their raw byte copy, not the normalised content part. Why: b22:62 says offline-run3.sh adds the end line from E04 on; the result field still sits beside process fields in operator lines; no split found by git grep 'concurrent paid line' in tools/evidence at f91f77541.

## other: studio CLI

- R-IDEA-10620 (missing, feature): When a studio subcommand does not exist, name the full command in the error (today 'studio album links' fails with "unknown studio command 'album'" although other album commands work). Why: src/cli/studio/studio_core.cpp:625 at f91f77541 builds the message from p.words[0] only.

## other: study governance (copy-guard rule files)

- R-IDEA-10603 (missing, documentation): Reword q9-rule-v3 and q9-cases-v3, which still say they are aligned to and decide Q9 for design v6.8, so they name the design that cites them; until then the H1 record states the reading. Why: git ls-tree of docs/lab/research-review-audit/agents-1210b/q9-q11/ at f91f77541 shows only q9-rule-v3 and q9-cases-v3 as newest (no v4); rewording waits for a later revision because it changes the hashed files.

## recover

- R-IDEA-10606 (missing, process): Keep experiment song files safe before cleanup: offline entries' indexed songs lived only under a run worktree's out/ folder, not in the bundles or the private results repository, so copy or back them up before any worktree removal. Why: Not checkable from the repository (MidiGenesis-out is out of scope for this read); no tracked backup step for worktree-only song folders found by git grep 'rc1-exec2' in tools/evidence and scripts at f91f77541.
- R-IDEA-10608 (missing, tooling): Paid driver lessons: stop a driver after a run of consecutive zero-token refusals instead of walking through later rows, and test the key switch with a driver-level mocked HTTP 400. Why: git grep for a consecutive-refusal stop in tests/tools and scripts at f91f77541 found none; no MG id in .autonomy/ledger.json.
