# Data model: MG-472 Agent findings view

## Critic findings record (stored)
Blob kind diagnostic, schema `mg.critic.findings/1`: {schema, task, role, basis, metrics[], unknowns[{metric, reason}],
findings[{id, metric, kind, bar>=1, bars>=1, track, value, typical, deviation, severity 0..1, confidence 0..1,
noteIds[<=32], locked, suggestedRole, text<=500, suggestion<=500}]} (<= 64 findings). Event `critic.findings`
{schema, record (blob hash), findings (count)}, subject = task id. One event per distinct blob per task.

## AgentFinding (read model)
source critic|result|critique_round; task id, task key, role; metric (empty for stated findings); kind; severity
(optional 0..1); level high|medium|low|not recorded; value/typical/deviation/confidence (optional); explanation;
suggestion; locked; note ids; track; bar; bars; candidate (rationale only); caveats[]; target; at (event time).

## NavigationTarget
track; fromBar, toBar (1-based inclusive); fromTick (barToTick(fromBar-1)), toTick (barToTick(toBar)); sections
(labels of song sections overlapping the bars, song order); notes (cited ids present in the head score), missingNotes;
inSong (fromBar <= the song length in bars: the bar after the last note end or the end of the last section, whichever is later).

## FindingsView
session, branch name, findings (FR-007 order), notes (damaged records), text().
