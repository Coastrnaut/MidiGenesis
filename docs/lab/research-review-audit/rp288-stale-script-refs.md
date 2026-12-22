# RP-288: docs lines that name deleted scripts

Research, 2026-12-22 (EST). Branch research-rp288 from research/paper 0786b94713 (the pin for every "unchanged"
check below). "On main" means origin/main 84a40fd35c. Table: [lane-d/stale-refs.tsv](lane-d/stale-refs.tsv), one row
per line and script name. The 2026-12-12 lane D version of that table (all missing paths, not only scripts) stays
readable at 0786b94713.

Question: which docs lines that name a deleted script are run instructions to update, and which are history to keep?

## Answer in words

- 2,093 lines in 107 files name a script that is gone from both main and research/paper.
- Research-owned pages: 1,241 lines in 42 files. One is a run instruction; it now names the successor. The other
  1,240 are records and are unchanged.
- Engineering-owned pages (`docs/lab/engineering/**`): 840 lines in 64 files. Not edited. 102 lines in 12 files look
  like commands in pages that may still be followed; engineering should confirm and re-point them (list below).
- The Mac channel copy (`docs/lab/macos.md`): 12 lines, all dated posts. Not edited.

## Classes

- **a, run instruction (update)**: the line tells the reader to run, call or import with the script now, in a page
  that is still followed. Updated so the successor is named.
- **a?, engineering to confirm**: a command-like line (python, pwsh, cmake -P, "run ...") in an engineering page
  that is not a dated record. Only a candidate: engineering knows which of its pages are still followed.
- **b, history or record (keep)**: frozen text; a map from old names to new ones; a dated audit, inventory, brief,
  review, plan or channel post; text about a pinned build. The old name is correct for its date, so the line stays.

| Owner | Class | Lines |
|---|---|---|
| research | a (updated) | 1 |
| research | b: dated record | 740 |
| research | b: frozen text (`round6/prompts.md`, `round6/experiments-r6.md`, `paper/v2/deviation-log.md`) | 310 |
| research | b: old-to-new map or dated status entry | 190 |
| engineering | a? (for engineering) | 102 |
| engineering | b: dated record | 319 |
| engineering | b: history, inventory or citation | 418 |
| engineering | b: frozen text (`claim-table-rules.md`) | 1 |
| Mac channel | b: dated post | 12 |

## The one research update

`docs/lab/research-review-audit/steer12-new-idea-proposals.md:96`, N2's REAPER arm, told the reader to import with
`docs/lab/engineering/owner-tools/daw/reaper_import_check.lua`. Git follows that file's rename to
`tools/daw/reaper_import_check.lua`, which is on main. The line keeps the old path and adds
"(now `tools/daw/reaper_import_check.lua`, RP-288)". The edit stays on the same line, so line numbers that other
records cite still match. No product check reads the file (git grep on main over tools, tests, cmake, scripts and
src).

Lines read and kept as records, with the reason: `steer12-reaper-automation.md:13` and `steer13/s6-product-direction.md:38`
(state "today" at a pinned commit); `build-ready-2.md:39,45` (branch locations as of 12-12); `rev16-placement-extra.md`
and `agents-1210/a9-paper-merge-map.md` (reader lists at their date); `reference/architecture/adr/0008-...md:28`
(the port history); `round6/paper-code-mismatches.md` (dated status entries); `eng-support/**` "Fix" and
"Acceptance test" lines (dated findings already handed to engineering); `idea-inventory/**` packets (quoted ledger
text).

## Records unchanged (verified)

`git diff --name-only 0786b94713 HEAD` lists only the table and the one updated page. For each of the other 106 files
with rows, the git blob at HEAD equals the blob at 0786b94713 (106 of 106), and `git status` shows no working-tree
change. Working-tree bytes differ from blob bytes only through the checkout's `core.autocrlf=true` line endings; the
stored content is byte-identical.

## For engineering (class a?, not edited here)

Each row in the table gives the deleting commit and, where known, the successor. Successors come from Git renames or
from `docs/lab/process/cpp-tooling-renames.md`; otherwise the row names the deleting commit.

| File (under `docs/lab/engineering/`) | Lines | Scripts named |
|---|---|---|
| `autocreator.md` | 52, 1538, 1810, 1862, 1902, 2034, 2046, 2058, 2064, 2096, 2811 | speckit_feature, offline_probe, ledger, agent_slot, perf/campaign ps1, check_claims_docs, studio_cli_check, hyperv-clean-vm, run-gates, round6_bootstrap, premerge_check, baseline_check, claim-table tests |
| `licenses-review/packaging-review.md` | 46 | check_package, sbom, distribution_check |
| `licenses-review/review-register.md` | 16, 17, 22, 42, 65 | sbom, test_sbom |
| `release/final-reconciliation-scope.md` | 46-51 | ledger, feature_evidence, final_reconcile |
| `release/final-reconciliation.md` | 3, 293, 533 | final_reconcile, baseline_check |
| `release/offline-regression.md` | 45 | check_package |
| `research/round2-iteration-1.md` | 117, 118 | research_backlog |
| `research/round2-musical-intelligence.md` | 6, 123 | research_check, research_backlog |
| `research/source-register.md` | 1707, 1740, 2050, 2336, 2384, 6241, 6485-6713 (20 "Test:" lines, every 12th line) | round3/round4_research_check, research_review_check, evaluation_protocol_check, provider_privacy_check, release_docs_check |
| `rounds/round6/process-rules.md` | 4, 34, 42, 65, 76 | ledger, speckit_feature, premerge_check |
| `rounds/round6/round6-plan.md` | 3, 1089, 1361, 1413, 1453, 1585, 1597, 1609, 1615 | as in autocreator.md |
| `rounds/round7/round7-plan.md` | 510 | piano-roll, journey and MCP Python oracles |

Many of these are probably records too (plans that describe ports, generated-report headers). The ask: for each page
engineering still follows, name the successor beside the old name (`mg_ledger`, `mg_repo_check`, `cmake -P ...`) and
leave dated text as written.

Mac channel: `docs/lab/macos.md:52` cites `tests/governance/r7/fp_flags_test.cmake`, which is now
`tests/governance/portability/fp_flags_test.cmake`. It is a citation in a rule summary, not a command. It is for the
lead on platform/macos-arm64, where the file lives.

## Method

1. Lists: every file on origin/main and on research/paper. Every script path ever deleted on main, from
   `git log --no-renames --diff-filter=D` (so a move counts as a deletion at the old path), with renames followed from
   `git log -M --diff-filter=R`. Script means `.py .ps1 .psm1 .sh .bat .cmd .lua .cmake`. Every path containing
   "holdout" was filtered out of each listing.
2. Scan: every tracked `.md` file under `docs/` (1,903 files) was read line by line. A script name counts as stale when
   it matches a deleted path (in full, relative to the page, or as a path ending) and no file of that path or name
   exists on main or research/paper. This is a refresh: research's own checker scripts that left main in
   4219f4b12f are still on research/paper, so their names are not stale here.
3. Classing: frozen and map files by name; engineering lines by owner, with command-like lines in pages that are not
   dated records marked a?; every command-like research line read by hand (the readings above).
4. Not checked: `.tsv`, `.json` and other non-`.md` docs; `specs/`; branches other than main and research/paper;
   whether each a? line is really still followed (engineering's call). The scan and classing scripts were throwaway
   (`python -I`, scratch folder) and are not committed.

## Proposed status

RP-288: done for research-owned pages (every line classed, the one run instruction re-pointed, records verified
unchanged at 0786b94713). The 102 a? lines go to engineering as a chore with no MG id. The ledger is not edited here.
