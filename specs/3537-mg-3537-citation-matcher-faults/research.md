# Research: MG-3537

## R1 Which tool holds "the citation matcher"

- Decision: `docs/lab/paper/tools/reread_audit.py` (`cites`), not `scripts/experiments/citations.py`. citations.py
  reads integrate.py's counting rule and the source files (MG-1116); it does no surname matching.
- Rationale: RP-735 finding 1 cites the re-read audit's false_match verdicts, which come from `cites`; 8f50caf6a adds
  `--precise` there.
- Alternatives: changing citations.py (rejected: no fault there; lead asked to keep any change small and only if needed).

## R2 Old behaviour for cases the old tool had no mode for

- Decision: plain matcher `match_lines` from `8f50caf6a^` (surname folded, as `cites` does); old `request()` from
  `10779d87b^` run with the new file's stand-in opener, temporary log and made-up key; old generator from
  `9aa264845^` on a scratch copy with one music_domain set to null.
- Rationale: these are the paths a reader used before; the clarification defines "fails before" this way.

## R3 Scope of "research's list"

- Decision (reversible lead decision): the fault list is RP-735's nine findings. MG-3537 closes the matcher faults
  (findings 1-2) and verifies the other fixes research made under RP-735 (findings 4, 5 in part, 7, 8). Findings 3,
  5 (reference list against register), 6 and 9 are not citation-matcher faults and stay open under RP-735, as its
  outcome text says ("Left: ...").
- Alternatives: hold MG-3537 until RP-735 closes (rejected: the ledger name is about the matcher; the left items are
  research's register and provenance work).

## R4 Recording

- Decision: recorded from a gate whose revision contains 10779d87b, 8f50caf6a and 9aa264845; not in the 09:00 record.
