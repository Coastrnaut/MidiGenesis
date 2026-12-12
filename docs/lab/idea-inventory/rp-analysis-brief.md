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
2. The implement step does the analysis. Write `specs/rp-NNN-<slug>/outcomes.tsv` with the columns
   `row_key  outcome  evidence  note`. It has one line per findings row and the same row_key. Outcomes:
   - `closed`: information only, kept. The evidence is the file:line or recorded result that settles it.
   - `proposed`: a new MG ask to engineering. The evidence names a file:line, the change and an acceptance test.
   - `reopened`: a recorded result contradicts the current text or claim.
   - `owner`: needs an owner ruling or a paid run. The note gives the exact question. Owner rows are never
     resolved by research.
   Commit after every 25 rows or fewer.
3. Write `specs/rp-NNN-<slug>/status.md`. It gives the outcome counts, a list of proposed asks (one line each),
   the owner questions, and its last commit.

## How to read sources

- A source path of the form `blob:<12hex>@<rev>` means: run `git show <12hex>`.
- Other sources are read at the path and lines given.
- Recorded results are read-only. They are in the repo and in `C:/GIT/MidiGenesis-out` (rc1/...).

## Rules (hard)

- **Holdout:** never open, list, copy, hash or search `out/r6-holdout`, `C:/GIT/MidiGenesis-holdout-backup`,
  `MidiGenesis-out/holdout` or `docs/lab/engineering/protocol/prompts/holdout.json`. Prune "holdout" in every
  search, and pipe `git grep` and `git ls-files` through `grep -v -i holdout`.
- **Never open:** steer.md, codex-wave-*.tsv, codex-exchange-*.tsv, docs/lab/owner/** or `.specify/feature.json`.
- **What you may edit:** only your own `specs/rp-NNN-*/` folder. Never edit src/, tests/, tools/, scripts/, CMake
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

Give the outcome counts, the number of proposed asks with one line each, the number of owner questions, the
last commit sha and anything blocked.
