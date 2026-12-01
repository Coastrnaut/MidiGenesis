# Research: MG-503 Candidate annotations

Sources: S891 (new, W3C Web Annotation Data Model: body/target, motivations commenting, bookmarking, tagging; creator),
S310 (registered, Amershi et al.: remember recent interactions; user control), S814 (registered, PROV-DM: provenance of
records).

## Decision: an annotation is a separate record about a candidate, not part of it
- Rationale: S891 models an annotation as a body related to a target with a creator and a motivation; the target is not
  modified. Notes (commenting), favourites (bookmarking) and tags (tagging) are three motivations on the same target, so
  one record per candidate holds them; the candidate and its music stay byte-identical.
- Alternatives: store notes inside the candidate record (rejected: would change content-addressed records and their
  hashes); a free-form file next to the song (rejected: not durable through the workspace service).

## Decision: append-only versions, latest wins
- Rationale: consistent with the other person records (plan history, region instructions); every save is traceable
  (S814). Clearing appends an empty version; the panel tells the person earlier versions stay in history and backups.
- Alternatives: overwrite in place (rejected: no history, and the view-preference store is meant for view state).

## Decision: annotations never enter role contexts
- Rationale: personal notes stay local (constitution VII); inclusion is an explicit per-request choice in MG-505.
