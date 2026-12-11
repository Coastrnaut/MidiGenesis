# Data model: RP-196 table

## Line (50)
#, id, source (file), severity (blocker | major | minor | conflict | unscored), disposition (ACCEPT | ACCEPT WITH
AMENDMENT | COUNTER | unscored), sections (v6.6), change (v6 §24), group (§25) and reviewer roles, closure evidence
(b103 §3.2), evidence state (owed item ids or "text only"), text check (author; not a PASS), PASS reviewer, PASS
verdict, PASS evidence path (empty until a named non-writer fills them).
Validation: 50 unique ids; one group each; PASS cells empty at writing.

## b140 major (13)
id, title, v6.5 disposition (fixed | default | owner), sections, v6.6 change, group, PASS columns (empty).

## Counts
by source, severity, disposition, group; PASS n/50, n/13; open blocker/major.
