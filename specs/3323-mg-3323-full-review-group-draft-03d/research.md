# Research: MG-3323

- Decision: derive entries from HookRecurrenceReport places. Rationale: MG-3831 places are read from pitches and rhythm (tags only set `tagged`), which is the draft's "note content, not motif tags".
- Decision: bars of a place = tickToBar(start) .. tickToBar(end - 1), 1-based. Rationale: a two-bar hook in bars 17-18 lists 17 and 18.
- Decision: searched = section types of every section, once each, in song order. Rationale: the draft fixture "searched verse, chorus".
- Decision: added list `returns`, schema name kept. Rationale: additive; MG-3831 fields keep their values.
- Finding: the label-only case is already handled by the place finder (tags do not make places); the new check proves it at the entry level.
- Finding: `studio melody recurrence` catalog output describes fields; its generated reference must be regenerated.
