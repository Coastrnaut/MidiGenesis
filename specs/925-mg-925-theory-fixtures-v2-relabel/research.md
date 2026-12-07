# Research: MG-925

- Decision: read version 1 inputs from the committed tree, not from the MG-924 generator. Rationale: validity.py does
  the same; keeps the two proofs independent. Alternative: regenerate dev in memory (rejected: hides v1 defects).
- Decision: re-dump only what validity.py re-dumps (labels, the we-10c note list); other note lists are copied as
  bytes. Rationale: byte identity; Python passes the bytes through.
- Decision: deep copies through parse of the committed bytes. Rationale: mg::Json copies share nested arrays and
  objects; Python's `dict(lab, ...)` is shallow but replaces every changed nested value, so a fresh parse is the safe
  equivalent.
- Decision: Python truthiness (`if v`, `lab["hard_negative"]`, `doc.get("chords")`) ported as one `truthy` helper:
  null, false, 0, "" and empty containers are false.
- Decision: manifest `indent=1` uses the same dumpsIndent1 as MG-924/926 manifests; verified by the byte test.
