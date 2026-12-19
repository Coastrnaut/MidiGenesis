# Research: MG-1487

- **Decision**: a separate reading beside the registered metric. **Rationale**: `groove.complementary_coverage` is read by
  the locked CHART and its source family is relied on by recorded evidence; a phrase argument cannot be added to a
  registered whole-song metric without changing its card. **Alternatives**: a new registry metric per phrase (rejected:
  phrases are chosen by the person, not fixed; and a registry change moves the e43/m3 captures).
- **Decision**: reuse the groove family's grid and slot rule through `detail::makeSixteenthGrid`. **Rationale**: the
  same swing, meter and rounding give the exact whole-range equality (SC-002) without copying code.
- **Decision**: onset-based membership. **Rationale**: the whole-song reading counts onsets; a held note does not
  occupy a later slot there either.
- **Decision**: song's last bar = bar of the last note's last sounding tick (end - 1). **Rationale**: a selection of
  silent trailing bars would only add empty slots and is not part of the song.
