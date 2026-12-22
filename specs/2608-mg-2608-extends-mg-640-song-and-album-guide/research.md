# Research: MG-2608

## Report fields
- Decision: the guide names `structure`, `items`, `satisfied`, `hard`, `constraint`, `requested`, `actual`, `region`, `section_index`, `section`, `start_bar`, `end_bar`, `hard_violations`, `asks`, `status`, `not_met`, all read from src/analysis/adherence/brief_parse.cpp (briefAdherenceJson, regionJson).
- Rationale: the real field names; the test proves each exists in a real report.
- Alternative: dotted paths such as structure.items (rejected: the MG-640 check treats dotted spans as tool or metric names).

## Failing brief
- Decision: `{"sections": [{"bars": 97}], "duration_seconds": 1}`: section 1 cannot have 97 bars; the duration item is a whole-song item.
- Rationale: both fail on any generated song; deterministic.

## Planted guide
- Decision: drop the lines between the markers and rerun the guide part of the check.
