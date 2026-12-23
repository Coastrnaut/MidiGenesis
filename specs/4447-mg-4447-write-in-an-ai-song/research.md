# Research: MG-4447

## R1 Where the mark lives

- **Decision**: in the payload of the line's own `branch.created` event, as `"run": "<run id>"`. It is written in the same
  transaction that makes the line, and only for a draft made by the person in an interactive program (kind user, not
  non-interactive, not a file import).
- **Rationale**: the event already exists, is written with the line, and is never changed afterwards. So the mark can't be
  added later (FR-001). No store schema change and no migration. The event outlives a close and reopen.
- **Alternatives**:
  - A new column on the branch record: needs a store migration, and gives nothing the event doesn't.
  - Trusting the name `brief/<run>`: any caller can make a draft with that name, so a foreign draft would pass. Rejected.

## R2 How a change says it is the run's own store

- **Decision**: an optional field on the change request, `ownRun` (the run id). It is allowed only with kind agent_patch
  (`ws.service.own_run` otherwise) and is never stored. The service compares it with the line's mark and checks that the
  head is still the version the line was made from. Only then does the AI-notes rule give way.
- **Rationale**: the narrowest key: one line, one run, one store. Every other check of `prepare` runs before it and
  unchanged: actor, agent off main, stale, locks, scope.
- **Alternatives**:
  - "Drafts are free": rejected by the lead and the owner's rule.
  - A new ChangeKind: wider, because every reader of kinds would need to know it.

## R3 Does the repair store a second song on the line?

- **Finding**: no. `cp::repairChart` stages its result with `detail::stageText`, which goes to `CandidateFlow::keep` and
  `CandidateFlow::save`. That save is one store transaction that appends an event; it does not commit a version.
  `sendWrite` reads the kept candidate's text for the result (`flow.resultOf`), and Apply commits that text to the main
  line as the person's change.
- **Decision**: the exception covers only the first store (head = fork point). First answer + repair works in a song made
  from an AI chart, because the repair never meets the AI-notes rule on the line. Tests on both routes prove it.
- **If that changes later**: a run that stores again would need "head = this run's last version" (the lead's note of
  2026-12-23). That isn't needed today, so it isn't built.

## R4 How to refuse before the send

- **Decision**: in `prepareWrite`, after `refuseBefore`, stage a stand-in change on the run's line with
  `WorkspaceService::stage`. `stage` runs `prepare` in a read transaction and writes nothing. The stand-in is what any
  whole new song does to the line:
  - an empty score with the run's writer;
  - kind agent_patch, actor `agent:writer`, `ownRun` = the run.

  `sendWrite` repeats the stage right before `sendOnce`. A refusal returns the service's code and message: the panel shows
  "Write refused (...)", there is no pending send, and Send is off.
- **Rationale**: the same `prepare` that refuses after the send refuses before it, for the same reasons:
  - locked material: the lock summary changes, an agent may not change it;
  - a missing or foreign mark, or a head that has moved;
  - a read-only song: `startRun` already fails, so there is no run.

  A refusal that depends on the answer itself (an unreadable chart, a decline) still comes after the send, as today.
- **Alternatives**: a separate "can store" predicate. Rejected, because it would drift from `prepare`.

## R5 Both routes

- **Finding**: the Claude API route (`ApiRouteVerbTransport`) and the Claude Code route (`CliRouteVerbTransport`) both
  reach `sendWrite` through the panel's single dispatcher. The fix is in `sentence_song`, below the routes. The tests use
  the existing `Api` helper (scripted provider; calls counted by the provider) and `Cli` helper (fake program;
  `programStarts()`).
