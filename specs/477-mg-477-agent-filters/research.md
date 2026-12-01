# Research: MG-477 Agent filters

## Facet semantics and counts

- Decision: OR within a facet, AND across facets; every value shows the number of records that choosing it would show.
- Rationale: S860 (Hearst 2009, Search User Interfaces ch. 8, section 8.6 Faceted Navigation): selections from different
  facets combine as a conjunction; query previews (counts per label) let people see the effect before choosing and
  avoid empty result sets. OR within a facet is the documented default here (S860 does not define it).
- Alternatives: AND within a facet (rejected: a task has one role, so two roles would always show nothing); counts of
  the current visible set only (rejected: not what a choice would show).

## Announcing the result count

- Decision: the summary "Showing V of M tasks" is one label, updated without moving focus, exposed with an accessible
  name and description that contain the whole sentence.
- Rationale: S861 (W3C, Understanding WCAG 2.2 SC 4.1.3 Status Messages): a short results statement such as "18 results
  returned" is a status message; the whole string, not only the number, should be conveyed.
- Alternatives: dialog or focus move (rejected: interrupts filtering).

## Whole song and all tracks

- Decision: exact values "Whole song" and "All tracks" (no expansion).
- Rationale: counts add up per single-valued facet; no assumption that a whole-song task did work in every section.

## Unknown provider profiles

- Decision: grouped by their id with "not configured on this computer" (MG-483 rule: never substitute).
