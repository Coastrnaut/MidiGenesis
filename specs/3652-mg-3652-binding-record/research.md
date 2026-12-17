# Research: MG-3652

- R1 Atomic pair: write both to `.tmp` names in the same folder, flush, then `os.replace` verdict then binding; the
  binding's presence is the commit point (a reader treats a verdict without binding as unbound). Alternative (one combined
  file) rejected: existing readers expect verdict.json.
- R2 Constants hash: accept.py's `rule_hashes()["constants_sha256"]` already fingerprints the constants; the binding copies
  rule_hashes whole. Decision: compare that field.
- R3 Check in C++: the refusal sits in product code so credit cannot depend on a script edit (A3).
