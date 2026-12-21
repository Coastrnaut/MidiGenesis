# Research: MG-2589

## R1 Which report is the "motif-recurrence report"
- Decision: the MG-1270 theme check (`mg.theme_check/1`).
- Rationale: it is the only per-theme, per-section recurrence report; it already counts statements per section, so the
  split needs no new musical analysis. The metric longform.theme_recurrence is CHART-read (decision 325) and stays.
- Alternatives: a new metric in the registry (rejected: changes the metric catalogue and CHART inputs).

## R2 Counting rule
- Decision: within-section repeats = sum over sections of max(0, statements - 1); cross-section returns = max(0, sections
  with statements - 1); share = returns / (song sections - 1), null for one section.
- Rationale: a theme played once in the song has 0 of both; the two counts add up to total statements - 1, so together
  they partition every recurrence into "inside a section" and "across sections".
- Alternatives: shares over realising sections only (rejected in clarification: counts follow what is played).

## R3 Compatibility
- Decision: additive JSON fields, schema id unchanged; readers ignore unknown fields (the album export embeds the object).
