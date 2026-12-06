# Research: MG-876

- Decision: use only the primary 2013 table. Rationale: MG-736 red-team findings 1 and 5; a wrong profile shifts every
  estimate silently. Alternatives rejected: values from later papers, code libraries or memory (secondary).
- Decision: stop at plan. Rationale: the primary source is closed access (publisher HTTP 403 to an automated fetch; no
  open full text in the scholarly index) and the brief forbids spending and credentials. Alternative rejected: enter
  unverified values behind a flag (they would still be unverified).
- Decision: Euclidean matching on sum-normalised vectors (MG-736 variant 1) when unblocked; re-derive the 12a/12b/12d
  values if the verified table differs.
