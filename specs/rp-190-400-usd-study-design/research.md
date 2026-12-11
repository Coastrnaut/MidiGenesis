# Research: RP-190

## R1 Which text is checked
- Decision: design v6.6 at 0f22c0c34, read from the git blob, not the working file.
- Rationale: v6.6 supersedes v6.5 (its header); the blob is what §23a hashes; a working-tree edit by another agent
  cannot change the result.
- Alternatives: v6.5 (stale; its closure items are fixed in v6.6); working file (mutable).

## R2 Independence of the arithmetic
- Decision: write the program from the formulas only (§13 U, §14 n_G, §23a F6 g_max and E_avail, §9 row 9-10 F4, §13.3 V),
  with inputs X, r, s, N, P, kappa = 1 and the grid; compare to stated values afterwards.
- Rationale: a re-run that copies stated numbers proves nothing. Exact integers (floor/ceil by integer division).
- Alternatives: reuse b149 or b103 code (not independent of the writers).

## R3 W
- Decision: W's value needs the proven per-request input bound (MG-1127), not yet recorded; the record checks W's formula
  and its disclosure-only role and marks the value BLOCKED. The F4 output term is computed.

## R4 The 6 findings
- Decision: FB-071, 072, 073, 075, 076, 078 (findings-backlog §11 counts "6 Yes"; b73 §4 cites the same commits).
- Placement reading: the entries were raised against the legacy S/W/S-nolock option-3 design and its trigger rule T1-T6.
  For GEN vs P+, each is mapped to a v6.6 section if its subject recurs there (money cap -> §13/§20 MG-1079; track names
  -> §4/§6.1 Q8 role table; brief overlap audit -> §3.1/§8), otherwise marked not applicable with the reason.

## R5 Dry hash
- Decision: apply §23a's byte rule to the blob at 0f22c0c34: `git cat-file blob <commit>:<path>`, check 0 CR bytes and
  exactly one line equal to "## Appendix Z (not hashed)", hash bytes [0, offset of that heading). Labelled dry: the
  ⟨LOCK⟩ fields are unfilled, so the hex is not H1.
