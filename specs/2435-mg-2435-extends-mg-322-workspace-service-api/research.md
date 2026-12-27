# Research: MG-2435

## R1 Where parity is checked
- Decision: in-process, at the calls both front ends end in (the CLI accept command against stagePromotion + commitPromotion).
- Rationale: the studio window cannot run in a core test; StudioDocument::stagePromotion/acceptPromotion only forward to these calls (src/gui/document.cpp ~923-945).
- Alternatives: driving the GUI (rejected: slot rule, slow).

## R2 Canonical path
- Decision: "same canonical path" is checked as the same workspace id and head through two spellings, plus the platform seam's `/tmp` mapping; the store exposes no path accessor and none is added.
- Alternatives: adding a canonicalPath() accessor (rejected: a public contract change without a finding).

## R3 Exact stale assertion
- Decision: a new exact check; the gated MG-322 line 127 is left alone (rule 8: no reopen).
