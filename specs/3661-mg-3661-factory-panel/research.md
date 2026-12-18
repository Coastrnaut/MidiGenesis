# Research: Song factory panel (MG-3661)

## R1 Run in process or start the command-line program

- Decision: call MG-3656 `runFactory` in the studio process on a worker thread.
- Rationale: one runner, one run folder (AC-2); src/gui has no process starts and the threat register allows QProcess
  only in five src/qt files; the runner already honours the PAUSE/STOP flags between cells.
- Alternatives: start `midigenesis_ws factory run` with QProcess (new launch surface, a second consent display path);
  a GUI send loop (a second path, rejected by AC-2).

## R2 How the table learns state

- Decision: the runner's `print` callback (one line per finished attempt) posts a queued signal; the page then reads
  `cellStates(runDir)` and `runStatus(runDir)`; a 1 s timer re-reads while running (FR-016).
- Rationale: the folder is the truth for the CLI too; the panel keeps no state that can disagree.
- Alternatives: keep a model in memory updated from callbacks (can drift on crash or external pause).

## R3 The route resolver

- Decision: the panel takes MG-3656's `RouteResolver` (arm, run folder → Route). The Claude Code route itself is
  MG-3665's `mg::qt::makeFactoryCliRoute` in mg_qt, which `midigenesis_ws factory` also builds (lead ruling: MG-3661 uses
  it rather than moving the host resolver); the studio shell's resolver gives the mock or that route with the connected
  program, whose version must equal the arm's. The CLI's pool reader moved into
  orchestration (`mg::factory::readCellsOrBriefPool`) for the same reason; not into the runner library, which would add
  an ai -> orchestration module edge (a cycle).
  Tests pass `makeMockRoute` through a resolver that refuses every other route.
- Rationale: one resolver (AC-2, FR-010); the mock and CLI routes the CLI host has are exactly the studio's routes; the
  api route stays `factory.route_unavailable` in both until MG-3655's factory route exists.
- Alternatives: a studio-only resolver (second path).

## R4 Approval of the plan (owner decision 201)

- Decision: Approve shows the plan table and the plan sha256 and calls `writeConsent(runDir, sha)` only on the
  person's click; Start calls the runner, which refuses `consent.required` when consent.json does not match run.json.
- Rationale: the runner owns the refusal; the panel cannot bypass it.

## R5 Usage readings

- Decision: the run page has two percentage fields and "Use these readings" (`writeUsage(runDir, five, weekly)`), and
  a "Read Claude Code's usage" button that calls the MG-3662 reader through the same studio route object when the
  route is cli. Source and age are shown from usage.json.
- Rationale: the runner's guard reads usage.json; the panel only writes what the person enters or the reader returns.

## R6 Song records and picks

- Decision: a Qt-free `listSongs(runDir)` walks at most three levels, keeps folders whose record.json has schema
  `mg.factory.song/1`, runs `checkRecord` on each, and sorts by relative path; `readPicks(runDir)` reads
  `0 Play first/picks.json` (`mg.factory.picks/1`) or `picks.json` at the run root, returning the picks in order.
- Rationale: testable without Qt; the same rules the CLI uses for checks.

## R7 Close during a run

- Decision: the shell asks; yes writes STOP and waits for the worker; no keeps the window open.
- Rationale: no orphaned sends, no resend on reopen (the runner marks an unfinished send uncertain).

## R8 Author name

- Decision: QSettings key `factory/author`; an empty name disables note and decision actions with a visible reason.
