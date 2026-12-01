# Research: MG-502 Compare metrics

Sources: S890 (new, JCGM 100:2008 GUM, clauses 7.1.4 and 7.2.1), S310 (registered, Amershi et al. guidelines: make
clear how well the system can do what it does).

## Decision: report every measured value with its units, its uncertainty and how it was obtained
- Rationale: S890 7.2.1 asks a reported result to define the measurand and give the estimate with its uncertainty and
  units; 7.1.4 asks to describe the methods and inputs so the result can be repeated independently. The comparison
  shows raw value + units, normalized value, the registry's confidence and explanation, the metric's confidence rule,
  and names the exact inputs (verified versions, registry version, style) with a fingerprint.
- Alternatives: a single composite score per candidate (rejected: acceptance forbids a universal quality score; hides
  unknowns); normalized values only (rejected: loses units).

## Decision: unknown stays unknown
- Rationale: the registry marks insufficient input as unknown; counting it as zero would fabricate a measurement.

## Decision: recompute, do not store
- Rationale: the stored versions are authoritative; the fingerprint makes a repeat checkable; comparing must work on
  read-only songs. Agreement with the measures stored at candidate creation is reported as provenance.
