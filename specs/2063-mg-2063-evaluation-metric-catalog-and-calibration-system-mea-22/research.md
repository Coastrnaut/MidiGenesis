# Research: MG-2063

## Versioning route
- Decision: new `_v2` ids, version 2, family `versioned`; old ids untouched (research ruling g019, MG-2063).
- Rationale: AC-2..AC-4 change values the CHART and the lock statistics read; the re-lock that would move the CHART to
  the new ids needs its own section 9 run.

## Voice pairing by part
- Decision: each part's highest sounding pitch at each onset; pairs of parts both sounding at consecutive onsets and both
  moving; parallel = same direction and interval mod 12 in {0, 7} at both onsets.
- Rationale: mirrors the old rule except the pairing; a chordal part is represented by its top line, the part's most
  audible voice.
- Alternatives: every voice of every part (re-introduces rank pairing inside chordal parts).

## Closing key
- Decision: the key in force at the section's last bar (latest key change at or before it, else the song key); final
  resolution uses the key in force at the last chord's bar.

## All leads
- Decision: score each lead (pitched, role Lead, >= 5 notes) alone through the baseline melody block on a copy of the
  song that holds only that track; weighted mean by interval count over leads where the metric is known; with fewer than
  two qualifying leads, copy the old value.
- Rationale: reusing the baseline code keeps the per-lead formula identical without editing it.
- Alternatives: re-implementing the eight formulas (duplicate code, drift risk).

## Weighted chromaticism
- Decision: raw = sum over non-scale pitch classes of min(1, 12 x time on the class / total pitched time); normalized
  raw / 5 clamped.
- Rationale: on the same 0..5 scale as the count (a class counts fully at its equal-temperament share of time, 1/12);
  distinct from `harmony.scale_alignment` (which is the plain out-of-scale time share).
