# Research: MG-2527

- Decision: keep all patch decisions per candidate in storage order (`sessionDecisions` is oldest first); the last is the outcome (as MG-475's map overwrite), the rest are earlier decisions.
  Rationale: identical outcome to MG-475; no new record. Alternative: a new decision-history API - unnecessary.
- Decision: the annotation is read with `candidateAnnotation` (latest version); empty content shows nothing.
  Rationale: MG-503 defines latest-wins and empty = cleared. Alternative: `taskAnnotations` per task - same data, but per-candidate read gives the damaged-record error per line.
- Decision: bar markers are parsed by a small hand-written scanner (no regex): word "bar"/"bars" at a word boundary, one space, digits, optional "-" digits; ranges with start <= end and width <= 64.
  Rationale: readable, deterministic. Alternative: std::regex - slower and harder to read.
- Decision: the successor context uses the existing rebase map inverted (successor -> original) within the task.
  Rationale: rebases are task-scoped events already read. Alternative: chase the chain - clarified to one step.
- Decision: text is appended after MG-475's line text: " Person's note: \"<note>\" (bars 5, 6, 7, 8, 9)." / " Earlier decision: rejected at <time> - reason: <r>." / " Supersedes candidate <short> (rejected - reason: <r>)."
  Rationale: MG-475 text stays a prefix and identical when nothing is added.
