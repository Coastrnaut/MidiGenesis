# Research: RP-236

## D1 Which words count
- Decision: use RP-233's terms list (round, Round N, R5-R8, round6/r6/r7/r8) and read each match by hand.
- Rationale: one shared list across RP-233..237. The section is short enough to read every match.
- Alternatives: an automatic count only (rejected: it cannot tell a path or quote from a planning use).

## D2 What replaces a live planning use
- Decision: the owner's words from O-18:14: "the feature backlog" for future work, "current engineering work" for
  work in progress; "a new MG id" instead of "a new Round 6 MG id".
- Rationale: uses the owner's own vocabulary.
- Alternatives: "the next release" (rejected: not the owner's word and not always true).

## D3 Typed pattern in the test step
- Decision: name the tests in words ("the governance and docs tests") and point to the engineering Gates rule in the
  same file, which already shows the exact command; MG-1164's named command replaces it when it exists.
- Rationale: no pattern in the research section, no copy of the command, one place to update.
- Alternatives: keep the command (rejected by FR-005); move it to a new file (rejected: a second home).

## D4 Paths and quotes with a round word
- Decision: keep `docs/lab/round6/paper-code-mismatches.md` (a gated-spec name in RP-233's allow-list; RP-234 decides
  renames) and every dated owner quote verbatim; list each in the file.
- Rationale: O-18:15 "frozen kept"; a path rename is RP-234's job.
