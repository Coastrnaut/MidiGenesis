# Research (MG-4968)

- Fault, read in the code: `checkStaleCandidate` takes the bars of the answer's changed notes, `prepareReapplication` the scope of the proposal. Neither holds the source
  bars, which never overlap the answer (MG-4151).
- Decision: read the source bars from the version's scope text. Rationale: it is stored since MG-4151, so earlier answers are covered, and every reader has the version.
  Alternative: new fields in the proposal record; rejected, promotions don't read it and earlier records lack them.
- Decision: also refuse without the merge option. Rationale: spec, clarifications. MG-4156's rule for all other proposals stays.
- Decision: only notes of the source count. Rationale: research's sentence names notes; harmony under the answer is already checked.
- Ways to accept an answer: `studio proposals accept` (both forms), the panel's Accept and "Prepare it on the current song"; ways to promote its draft: `song.promote`,
  `studio branch promote`, `midigenesis_ws promote`, the window's Promote candidate. The commands and the MCP tool print the shared
  sentences; the window builds its own list from the same finding (src/gui/promotion_notice.cpp), in the same words.
