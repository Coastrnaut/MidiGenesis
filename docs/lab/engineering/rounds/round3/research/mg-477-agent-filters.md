# MG-477 Agent filters: research notes

Round 3 research note. Two new sources (S860, S861) inform MG-477; both are recorded in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S860 | Hearst, Search User Interfaces (2009), ch. 8 | 8.6 Faceted Navigation; 8.6.1 | Selections from different facets combine as a conjunction; per-label counts preview each choice and avoid empty results. | Five facets with a count beside every value let the musician narrow agent work without dead ends. | Free-text search only (rejected: no counts); AND within a facet (rejected: always empty for single-valued facets). | `core.agent_filters` oracle |
| S861 | W3C, Understanding WCAG 2.2 SC 4.1.3 Status Messages | Intent; Examples | A results statement such as "18 results returned" is a status message; convey the whole string when it changes. | One summary sentence updated in place, whole text as accessible name. | Number only (rejected); focus move or dialog (rejected). | `test_agent_filters_panel` |

Decisions without an external source:

- OR within a facet (S860 does not define it): a task has one role, region, state and provider, so AND within those
  facets could only ever show nothing.
- "Whole song" and "All tracks" are exact values, never expanded, so a whole-song task is not presented as work done in
  every section.
- Unconfigured provider profiles are listed under their own id with "not configured on this computer" (MG-483 rule).
- Filters are view state only; nothing is written, sent or started.

Limitations:

- The panel is undocked until the shell hosts it; no screen-reader session was performed (automation only).
