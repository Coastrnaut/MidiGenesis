# Research: common-pattern labels (MG-3383)

## R1 What counts as common
- Decision: a shared sequence is common when at least 2 declared background pieces hold it; a hit row is a common
  pattern when at least 0.8 of its shared sequences are common.
- Rationale: one piece can be a coincidence or the reference itself; 2 is the smallest number that says "shared by
  others". 0.8 keeps a distinctive copy with a common opening a near-copy (AC-2 asks that nothing real is hidden).
- Alternatives: the weighted overlap below a ratio of the overlap (rejected: no source, depends on N); any common
  sequence (rejected: it is the planted fault).

## R2 Source
- Decision: the background pieces' labels, with how many of the row's shared sequences each holds.
- Rationale: the background is the person's declared, provenance-checked corpus (MG-1242).

## R3 Byte identity
- Decision: no new key without a background. The golden run has no background (its weighting block says
  "no background corpus declared"), so it stays byte-identical.
