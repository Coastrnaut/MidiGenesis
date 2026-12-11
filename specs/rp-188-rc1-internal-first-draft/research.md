# Research: RP-188

## R1. Which reviews are dispositioned here

- Decision: b139 (17 findings) and b133 (15 items: J1-J7, L1-L8) get one row each; b115/b117 and b118/b123 are
  listed with their totals as prior passes; RP-C items R19-10, 25, 26, 27 get one row each.
- Rationale: the ledger acceptance names b139 and b133; b115 and b118 were closed by their own fix logs (b123: 27
  applied, 2 partial).
- Alternatives: re-disposition all 70 findings of four reviews (rejected: duplicates closed records, no acceptance
  asks for it).

## R2. Re-check scope

- Decision: every place changed by b142 (b139), b137 and b138 (b133), checked at the current line against its cited
  source; plus a whole-file slot list and outcome screen.
- Rationale: matches the clarification; finite and checkable before 23:59 EST.
- Alternatives: a full claim audit of both files (rejected: b115/b118 did that pass; not feasible tonight).

## R3. Slot markers

- Decision: a slot is every bold bracketed marker (`**[`) in either file: manuscript `RC1 SLOT A-J`, `SLOT K`, `SLOT L`,
  `[post-run: ...]`, `[RC1 placeholder ...]` and `[T6: ...]`; technical report `TR SLOT 7`, `7.1`, `7.2`. Each is listed
  with its text. (Table 11 cells that name a slot, such as "SLOT G", are references, not slots.)
- Rationale: these are all the fill markers the drafts use (b123 #17 uses `[T6: ...]`; the post-run markers are listed by the same search).

## R4. Outcome screen method

- Decision: list every line in both files that mentions RC1, R-1..R-6, a P lane (P1-P5), lane O or an E-number, and
  read each one; a line is an outcome sentence if it states or implies a run's grade, rate, count of passes or
  failures, or an effect's direction or size. Process facts (caps, dates, run status such as "not run", deviation
  items) are not outcomes.
- Rationale: plain-words method, reproducible with a search for those names.
- Alternatives: number-only scan (rejected: misses verbal outcomes such as "held").

## R5. Commit evidence

- Decision: each disposition names the commit whose log entry records the edit (ca2cbeb8c, 4cd677201, 75b5553dc),
  checked with `git log -- <log file>`; edits made by this feature are recorded as "this feature's commit" (lead).
