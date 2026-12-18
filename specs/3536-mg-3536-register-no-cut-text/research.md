# Research: MG-3536

## R1 Where the text was cut

- Decision: the three cuts in integrate.py before 7593af560 were `finding[:160]` (two places, in
  `collect_responses`), `title[:90]` (in `redteam_side`) and `review_status[:80]` in the Markdown table. 7593af560
  removes all three and adds `cell(text)`, which joins whitespace and shows `|` as `/` so a whole text fits one table
  line.
- Rationale: read from `git show 7593af560 -- docs/lab/paper/tools/integrate.py`.
- Alternatives: none needed; the ledger row asks only that nothing is cut.

## R2 How "not cut" is measured

- Decision: compare with the claim files (`evidence/literature/C*.json`), the generator's input, not with a length.
  JSON titles must equal the source title; Markdown must contain the folded text whole.
- Rationale: a length test cannot show that a text is whole; a source comparison can.
- Alternatives: counting texts that end mid-word (rejected: misses cuts that land on a space).

## R3 Before numbers

- Decision: run the generator from `7593af560^` on the current inputs. Result: 163 of 547 titles cut; on the current
  inputs no verdict is longer than 80 characters and no finding is shown (no unanswered findings), so the verdict
  count before is 0 on these inputs. The ledger's "98 verdicts and 189 titles" came from an earlier register; the
  outcome text of RP-650 also says 163 of 547.
- Alternatives: none.

## R4 Recording

- Decision: MG-3536 is recorded on a later gate whose revision contains 7593af560 (lead 2026-12-18); it stays out
  of the 09:00 record.
