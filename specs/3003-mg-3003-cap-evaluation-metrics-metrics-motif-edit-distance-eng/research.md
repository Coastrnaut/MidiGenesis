# Research: MG-3003

- Decision: do not change `development.motif_edit_distance`. Rationale: the range declaration and genre statistics the CHART reads hold its values; a change of meaning is a new `@2` metric, a registry row (decision 325), which needs a ruling. Alternative: an option on the metric (rejected: the same value id would carry two meanings).
- Decision: a report beside the metrics (pattern MG-3056). Rationale: gives the reader the theme after the intro without touching what the CHART reads.
- Decision: intro = section type "intro" or label starting "intro", case ignored, only before the first non-intro section. Rationale: both fields are used by the song format (score.h comments name "intro" for both); a later intro-like section is not the opening.
- Decision: re-cut from the first note after the intro. Rationale: the metric's cutting from cell 0 rarely lands on the intro end; re-cutting aligns the theme with its own statements.
- Decision: distance and exact repeats only, no classes. Rationale: smallest reading of the ask; classes stay with the metrics.
- Decision: repeat `levenshtein` locally. Rationale: the metric source stays byte-identical, so there is no doubt about the metric values.
