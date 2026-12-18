# Research: MG-3585

- Committed MG-769 blob digest = 43dd397e... = `supersedes.sha256`; the Windows working copy has CRLF (autocrlf), so the
  check hashes LF-normalised content (equal to the committed bytes).
- At 2966226db and at 25c2cb062 the fixture manifest digest is b9cc8ccd... and the sealed hash file 647199e7..., both as
  recorded.
- 2966226db is an ancestor of 25c2cb062.
- `mg_evidence build check record` reads only evidence-build.json (live); it is not reused, so the live check and its
  waiver are untouched. Its `recordProblems` would flag the held record's empty `checked` list; that is the making-live
  step, out of scope.
- Alternatives: a C++ verb in mg_evidence (rejected: a new public command for a one-record check); Python (not allowed
  outside scripts/experiments).
