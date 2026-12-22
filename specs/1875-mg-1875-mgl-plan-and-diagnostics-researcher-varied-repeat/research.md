# Research: MG-1875

- Decision: build on the MG-792 section transplant rather than a new copier. Rationale: one planting library; the
  transplant already chooses source and target and labels every change. Alternative: add `varied_repeat` to
  copyTransformNames (rejected: changes the copy list and the E32 type list).
- Decision: vary by a whole-step pitch move with timing, length and velocity kept, so each varied note still pairs with
  its source note and the recount is exact.
- Decision: V = round(f x N) with halves up (`std::floor(f * N + 0.5)`); the label states V, N and V/N; no band.
- Decision: drum and percussion tracks (channel 9 or role Drums/Percussion) are copied but not counted or varied.
- Decision: refusals transform.bad_fraction (f < 0, f > 1 or not finite); transform.no_source when N = 0; the
  transplant's own refusals pass through.
