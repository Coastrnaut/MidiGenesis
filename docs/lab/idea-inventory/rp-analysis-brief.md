# Brief: analysing one RP findings record (RP-239..258)

Shared brief for research agents. Each agent gets one RP id and one worktree, and works only there.

## Goal

Every row in `docs/lab/paper/findings/RP-NNN.tsv` reaches one outcome, with evidence. The design is in
`docs/lab/idea-inventory/rp-findings-design.md`, and the record's acceptance text is in its ledger entry in
`docs/lab/paper/ledger.json`.

## Steps

1. Run the eight Spec Kit skills, in this order, for `specs/rp-NNN-<slug>/` (the spec path is in the ledger entry):
   specify, clarify, plan, checklist, tasks, analyze, implement, converge. Before running them, set
   `SPECIFY_FEATURE_DIRECTORY=specs/rp-NNN-<slug>` and `SPECIFY_FEATURE_NO_PERSIST=1`. Never touch
   `.specify/feature.json`.
   - Run clarify autonomously: take the recommended default and record it.
   - Tick the checklist items before analyze, fixing the spec or plan for any item that is not met.
   - Commit after every skill.
2. The implement step does the analysis. Write `docs/lab/paper/findings/RP-NNN-outcomes.tsv` (this folder stays
   off main) with columns `row_key  outcome  evidence  note`, one line per findings row, same row_key. Outcomes:
   - `closed`: information only, kept. The evidence is the file:line or recorded result that settles it.
   - `proposed`: a new MG ask to engineering. The evidence names a file:line, the change and an acceptance test.
   - `reopened`: a recorded result contradicts the current text or claim.
   - `owner`: needs an owner ruling or a paid run. The note gives the exact question. Never resolved by research.
   Commit after every 25 rows or fewer.
3. Distil the rows into a new section of the merged rules file `docs/lab/paper/rules/RP-723-rules.md` (this one goes to main).
   Owner 2026-12-12: main gets a short instruction set, not raw tables. Format:
   - a title and one line saying what kind of feature, experiment or prompt the rules apply to;
   - numbered rules, each one imperative line, then `Why:` (one line) and `From:` (the row_keys or RP ids it
     comes from, at most 3; give a count if more). Merge duplicates; aim for 5-25 rules; plain English;
   - a short `Checklist items` section: the rules rewritten as `/speckit-checklist` questions
     ("Does the spec state the budget-matched baseline?");
   - a short `Prompt guidance` section, only if some rules apply to prompts or agent briefs;
   - no row tables, no copied source text beyond 15 words. Target under 8 KB.
4. Write `specs/rp-NNN-<slug>/status.md`: outcome counts, proposed asks (one line each), owner questions, the
   rules file path and its rule count, last commit.

## How to read sources

- A source path of the form `blob:<12hex>@<rev>` means: run `git show <12hex>`.
- Other sources are read at the path and lines given.
- Recorded results are read-only. They are in the repo and in `C:/GIT/MidiGenesis-out` (rc1/...).

## Rules (hard)

- **Holdout:** never open, list, copy, hash or search `out/r6-holdout`, `C:/GIT/MidiGenesis-holdout-backup`,
  `MidiGenesis-out/holdout` or `docs/lab/engineering/protocol/prompts/holdout.json`. Prune "holdout" in every
  search, and pipe `git grep` and `git ls-files` through `grep -v -i holdout`.
- **Never open:** steer.md, codex-wave-*.tsv, codex-exchange-*.tsv, docs/lab/owner/** or `.specify/feature.json`.
- **What you may edit:** only your own `specs/rp-NNN-*/` folder, `docs/lab/paper/findings/RP-NNN-outcomes.tsv` and
  your own section of `docs/lab/paper/rules/RP-723-rules.md`. Never edit src/, tests/, tools/, scripts/, CMake
  files, CLAUDE.md, ledger.json, findings tables, deviations.md or frozen files.
- **No builds or tests:** no builds, no ctest and no product binaries. No paid API calls and no network
  downloads.
- **Git:** commit only named files. No `git pull --rebase`, no stash, no push, no merges. The lead merges.
- **No attribution:** no Co-Authored-By or AI attribution in commits or files.
- **No sub-agents:** do not start agents or workflows of your own.
- **Language:** plain English, short sentences. Avoid the words "round" and "R6"/"R7"; write "cycle".
- **If you stop:** if you stop for any reason, commit what you have first. If resumed, continue from your last
  commit and outcomes.tsv.

## Report (final message, under 150 words)

Give the outcome counts, the rules file path and rule count, the number of proposed asks with one line each, the number of owner questions, the
last commit sha and anything blocked.
