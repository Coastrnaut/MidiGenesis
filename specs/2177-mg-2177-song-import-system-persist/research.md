# Research: MG-2177

## Where to keep the map

- Decision: on each track (`Track::sourceTrack`), saved as `"source_track"` only when >= 0; the import report also lists
  the map for the import run.
- Rationale: the song document is the one durable store the workspace keeps (Studio 2.0 rule: no competing store). The
  same "absent when unset" pattern kept bytes for MG-438 groups and MG-3582 source routes.
- Alternatives: song metadata string (fragile, parsing), a workspace table (needs a migration and a second home), only
  the report (lost on reopen, fails "persist").

## Inside "source" or separate key

- Decision: separate key `"source_track"`.
- Rationale: the "source" object requires both port and channel (MG-3582); a kept empty lane has a file track but no route.

## Matching rule for note.hanging

- Decision: when any track carries a source track, candidates are the parts whose `sourceTrack` equals the warning's
  track; otherwise all parts (old behaviour). No fallback (spec clarification 2).
- Rationale: names the exact source and removes false ambiguity across tracks.

## Source track name

- Decision: the inspector reads the name from the matched parts' import (the SMF track name is the part name, or the part
  name with " chN" when split); the report entry carries the raw SMF track name for readers with the report.
  The finding uses the report entry name when the report has the map, else omits the name.
