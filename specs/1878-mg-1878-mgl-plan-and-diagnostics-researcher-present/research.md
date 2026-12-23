# Research: MG-1878

## Decision 1: input
- Decision: MG-668 instrument reports, read field by field (`given`, `pass`), as the MG-2632 baseline reader does.
- Rationale: the report already holds every per-field verdict; the reader changes none.
- Alternatives: re-running the instrument from plans and briefs (needs scores; duplicates the instrument).

## Decision 2: load
- Decision: the number of `given: true` fields in `plan_vs_brief`; when the report has no `plan_vs_brief`, in
  `score_vs_plan`. The part used is listed per song.
- Rationale: the brief's simultaneous constraints are the plan-versus-brief fields; without a brief, the plan's own
  declarations are the constraints.

## Decision 3: rate
- Decision: passed / given over fields, rounded to 6 decimals, null when given is 0; plus songs whose given fields all
  passed (a song with load 0 never counts).
- Rationale: a field rate is comparable across loads; the all-passed count shows the song view.

## Decision 4: skipped inputs
- Decision: any input whose schema is not `midigenesis.adherence_instrument/1` is skipped and its index listed.
- Rationale: mixed folders of reports are common; nothing is counted silently.
