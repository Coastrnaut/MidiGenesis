# Research: MG-3762

- Decision: move onsets onto kicks (keep ends), never delete. Rationale: S5 measured that `--kick-bass` reached its
  lock by thinning the bass; the edit must keep the line. Alternative: shift whole notes (keeps length) (rejected as
  default: a moved-later note would overlap the next one more often; length is kept only when the end cannot be).
- Decision: window default one 32nd note (PPQ/8 ticks). Rationale: S5's acceptance used "within 1/32 of a kick";
  larger windows start moving syncopated anticipations, which are part of the groove.
- Decision: chart output through the MG-3714 importer. Rationale: the importer already guarantees the round trip of
  every note; no second chart writer. Alternative: edit chart text in place (rejected: patterns are shared between
  sections, so a per-note move has no single place in the text).
