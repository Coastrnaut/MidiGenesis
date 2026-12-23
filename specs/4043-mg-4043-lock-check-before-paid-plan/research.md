# Research: MG-4043

Read in the code of this branch on 2026-12-22.

## D1: What can be known before the plan exists

- **Finding**: a session starts when its plan compiles over the open song and the lock rule accepts the result (`orch::compileOverSong`, MG-3947).
  A locked track passes when the plan has a track of that name and the same tempo and metre. A locked section, chord or region passes only
  when the plan gives the same music there.
- **Decision**: try the plan that the built-in planner makes from the same brief. It has the brief's tempo and metre, which the approval uses too,
  and the usual track names.
- **Alternatives**: refuse every song with a lock: stops cases that work today. A list of rules per kind of lock: a second lock rule beside the
  shared one. Ask the AI to keep the locks: another request text; out of scope.

## D2: Where the stand-in plan comes from

- **Finding**: `SongSessionPlanner::planOffline` plans and stores in one function and needs an announced fallback.
- **Decision**: move its planning part unchanged into `builtInPlan(base)`; `planOffline` calls it and stores as before.
  `composer::standInPlanText(base)` gives the text as the approval would build it (`generationPlanText`), or nothing when no plan can be made.

## D3: Who decides

- **Decision**: `ComposerSessionService::lockInTheWayOf(planText)` runs the same private `compilePlan` as the start, with the same guard settings,
  and returns the reason or nothing. The page never judges a lock itself.

## D4: Order in the request

- **Decision**: save the brief, then check, then ask for the connection. Asking for the connection can open the consent question, and the first
  provider step reserves budget. The check changes no field that belongs to the plan under review.

## D5: Order in the approval

- **Finding**: `approvePlan` stores the adoption and the session before `startFromPlanText` can refuse. The page then says that the plan is
  approved but did not start, and the plan cannot be approved a second time.
- **Decision**: check right after the generation text is made and before `adoptAndStart`. The refusal of the session start stays as it is for a
  lock that is set between the two (the same turn of the event loop, so in practice never).

## D6: The repair question

- **Decision**: no check before it. It belongs to the request under way, and its answer is what makes the paid plan usable.
