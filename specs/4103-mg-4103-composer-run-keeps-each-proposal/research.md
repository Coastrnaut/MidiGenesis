# Research: MG-4103

## R1 The fault (main ddf6e82066)

- composer_session.cpp:446-456 runAsync runs `Coordinator::run` on a worker thread; rows are not approvable while it runs.
- coordinator.cpp:941 `runRole`, :968 `collect` -> `queue`: answers stay in `queued_` until review.
- composer_session.cpp:758-800 `persist`: `if (!coordinator_ || isRunning()) return okStatus();` then stores a candidate
  for every staged proposal; called from the watcher's finished handler (:151-156) and cancel.
- With tools on and a durable session, durable_role_loops.h records every turn (replayed on resume). Tools-off sends
  (roles/role.cpp:512) have no record.
Decision: the fault is real as the ledger says.

## R2 Where to store during the run

Decision: on the run thread, through a store connection from `StudioDocument::workerStoreFactory()` and a workspace
service over it, with the existing candidate save (`ws::saveCandidate`).
Rationale: the durable tool loops already write from the run thread this way (composer_session.cpp:340-352).
Alternatives: pause the coordinator after each role and save on the GUI thread (a new session status and a restart per
role; more change to the run's flow); a blocking queued call to the GUI thread (deadlock risk, see plan).

## R3 What a stored answer is

Decision: one candidate per proposal of the answer: the base score of the run with that proposal applied, as the end of
the run would store it (same stem "session/<proposal id>", same reason text, same author reference).
To check in implement: the function that applies one proposal to the run's base without staging (the session state's
staging is used at review; a read-only apply is needed, or staging in a scratch copy).

## R4 Reopening after a crash

Decision: a run marker (workspace draft) written before the first request and cleared at the normal end; on reopening,
when the marker is there and the run was tools-off, the status says "The AI run was interrupted; its stored answers are
listed in Approvals. Nothing was sent again." No resume is offered for it (clarification 1).
To check in implement: whether the MG-611 resume record can carry this (state "interrupted", origin not "plan") without
offering Resume; otherwise a separate draft key.

## R5 Tests

- Core: a coordinator with a scripted provider (good, good, failure) and a hook that records the order; the hook is
  called twice before the third send; a hook error stops the run before the next send.
- Studio: ComposerSessionService on a song folder with a MOCK provider answering good, good, failure; at the third
  request two candidates are in the folder; after the run two are listed and the record counts three requests; a window
  closed during the run (crash stand-in) then a new window: two listed, 0 requests; a folder that refuses the second
  write: 2 requests, 1 kept, the status names the reason.
- Plant `MG_PLANT_MG4103`: the hook stores nothing (storing at the end only).
