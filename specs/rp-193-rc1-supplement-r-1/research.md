# Research: RP-193

## R1. Check set
- Decision: block-checks §3.3 counts (R-1 15, R-2 17, R-3 18, R-4 21, R-5 16, R-6 18 = 105); definitions at lines
  78-92 (K01-K15) and 113-119 (E1, E2, S1-S4, D1).
- Rationale: the acceptance's "15-21 checks" is this table.

## R2. Record-section boundary
- Decision: lines 1-146 (scope, fit log, expected lines, check definitions, evidence list) are pre-run text (line 3:
  "written 2026-12-09 before any supplement call"); the Record section (line 434 on) holds the run record and is read
  only after T6.
- Alternatives: copy the recorded verdicts now (rejected: predecessor T6 not passed).

## R3. Protocol integrity
- Decision: `sha256sum` of the file at HEAD and `git show 943095e2f:<path> | sha256sum`; `grep` of the value in
  fe52db931's `rp031-stage1-commands.md`; `git log 943095e2f..HEAD -- <path>` empty. Same for the stage 2 text.
- Result at writing: all equal 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205; no later commit;
  stage 2 text equals cbab5b650109fbd698444259269b3ab53cec83192a3435de0a36e3321a57138b.

## R4. Wording screen
- Decision: search the report for: p value, p =, test, significant, interval, effect, better, worse, improved, more
  than, less than, rank, pooled, overall, combined, average across; read each hit; a hit is a violation only if it makes
  a pooled or inferential statement (rule text that forbids them is not).
