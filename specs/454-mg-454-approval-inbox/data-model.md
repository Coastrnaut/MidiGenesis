# Data model: MG-454 Approval inbox

## InboxItem (read model, never stored)
kind plan|patch|milestone; session id, mode, branch name; stage (plan, foundation, sections, arrangement, review,
approval); wholeSong, fromBar, toBar (task region); tracks touched (sorted); role; task key and id; queue; candidate
record hash; provider profile, model label, mock; added/removed/modified; milestone name; plan digest and last plan
choice; stale; createdAt (candidate time, session time for plans and milestones).

Sort key: stage order, whole song before sections, fromBar, queue, createdAt (stable).

## CandidateComparison (read model)
sides A and B (B empty = base): role, profile, model, mock, counts, footprint; onlyA, onlyB, common (patch operations
compared by canonical content); readable differences; metrics (id, base, A, B; unknown = absent value).

## Decisions
Existing MG-338 decision records + `mode.decision` events (MG-367); nothing new.
