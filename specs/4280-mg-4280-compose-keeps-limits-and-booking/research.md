# Research: MG-4280

Read on main 496b67fb6a.

## R1 Is the fault real?

- **Decision**: yes, on both ways.
- **Evidence**: `src/gui/mainwindow.cpp:1769-1784` (Claude) and `:1848-1856` (local) pass `prices` and `unpricedApproved` and
  nothing else. The factory then uses default limits, all 0 = unlimited (`src/qt/provider_factory.cpp:278-283`), and adds no
  `persistent_budget` layer without `persistentBudget`. The composer session (`mainwindow.cpp:560`) and the Create page
  (`src/gui/ai_connection.cpp:305`) call `applySpendSafety`.
- **Still checked today**: the price of a billable model, and with Claude the number of requests per session of the Models
  panel (`mainwindow.cpp:1744-1748`).

## R2 Which code gives the limits and the entry?

- **Decision**: `MainWindow::applySpendSafety`, called on the window's thread before the job starts; the job copies the result.
- **Rationale**: it is the one place that reads the limits, prices and approval and binds the song's record. Its port opens
  its own connection on the calling thread, so it may be used from the job thread (the Create page does that).
- **Alternatives**: a second reading of the settings in the job: a copy that can drift. Rejected.

## R3 How do limits hold over several Compose jobs?

- **Decision**: the window keeps one `BudgetSession` per way: the ledger of what was used, and a lock. A job waits for its
  turn, its chain's budget layer continues from that ledger, and the job stores the ledger back after the plan.
- **Rationale**: each Compose builds a new chain, whose budget layer starts at 0. With the ledger carried over, the existing
  check, its wording and its rule for unknown cost all apply unchanged.
- **Alternatives**: (a) lower the limits by what was used, as `ProviderStudio::runProvider` does: a rest of 0 means
  "unlimited", so it needs its own check for used-up limits, and the message shows the wrong limit. (b) Keep one chain for
  all jobs: the chain holds the job's own cancel flag and consent check. (c) Enforce the limits in the song's record: no
  limits without a workspace. All rejected.

## R4 What does the notice say?

- **Decision**: when the budget layer or the record stopped the plan, the job replaces the note before MG-4051 shows it:
  what stopped it in plain words, how many requests were sent, and that nothing (more) was sent.
- **Rationale**: the present note counts attempts, so it says "after 1 request(s)" for a request that never left. For a
  person watching their spending that is wrong.
- **Alternatives**: change the note in `planWithStructuredFallback`: it does not know the budget layer. Rejected.

## R5 Neighbouring branches

- fix/mg-4227-layer2 adds `o.liveNetwork` after `ProviderChainOptions o;` and a capture at the end of both lambdas. This
  change edits other lines. Checked with `git merge-tree` after the code is written.
- feat/mg-4260-3939-one-answer-rule changes `src/qt/provider_factory.cpp`; checked the same way.
