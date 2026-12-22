# Research: MG-1619

- Decision: overlap of the sounding span, both sides. Rationale: a sustained note changed before the chorus is heard in it; moved notes
  were heard in both places. Alternative: newer side only (rejected: a removed sustained note would be missed).
- Decision: read tempo and key positions from the scores. Rationale: `VersionDiff::song` names the setting only; widening the diff struct
  would change every diff reader. Alternative: add positions to VersionDiff (rejected: larger change, more readers).
- Decision: "in force at the first beat" counts. Rationale: a slower tempo set two bars before the chorus slows the chorus. Alternative:
  only changes inside the section (rejected: misses the common "tempo change on the bar before").
