# Research: MG-2472

- Decision: build five standalone ACs and split seven. Rationale: the wave rule splits ids over ~3 h; AC-9 needs the
  provider prompt builder, AC-12 real audio, AC-3..6/8 are broad residuals touching other features' contracts.
- Decision: review over records, not inside the loop. Rationale: MG-374 records are frozen and event sourced; a read-only
  view cannot change resume behaviour. Alternative: new fields in round records (rejected: changes stored schema).
- Decision: patch identity by content hash (kind patch). Rationale: the blob layer names patches by `contentHash`; a
  caller-supplied hash is always verified (MG-321 rule).
