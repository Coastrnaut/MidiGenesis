# Research: MG-3591

## R1 Byte-identity
- Decision: plan on every export; `planChannels` keeps a document channel when it is free or compatibly shared
  (channel_plan.cpp: `docOk` branch), so songs without clashes keep their channels; goldens and the proof A corpus pin it.
- Alternatives: run the plan only above 16 lanes (rejected: misses clashes in small songs).

## R2 Source port
- Decision: SMF port meta (FF 21) when present, else 0; source channel = first channel event of the track; no channel
  event → none (-1).

## R3 Lane references in MCP
- Decision: one resolver (`findLane`) for every track field; bare names keep working when unique; ambiguous names are
  refused `lane.ambiguous` listing ids; this changes behaviour only for songs that today silently pick the first match.
- Risk: MCP goldens that relied on first-match with duplicate names; none expected (MG-3580 L1 listed three tools only);
  any golden change is reported, not silently regenerated.

## R4 Multi-port naming
- Decision: `<name>-port<N>.mid`; one port used → the plain name.
