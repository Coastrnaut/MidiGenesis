# RP-224 review forms

Copy one form per target doc into that doc's review record (a new file next to this one, named after the doc's
target id, for example `review-T5.md`). Results go in `specs/rp-224-plain-english-pass-research/status.md`.

## Part A: non-writer reader review

- Doc (target id and path):
- Commit reviewed:
- Reviewer:
- Eligibility: "I did not write or edit this doc under RP-224." (yes / no; a "no" voids the review)

| Check (checklist.md) | Yes / No | Where it fails (line or section) |
|---|---|---|
| 1 Terms defined at first use | | |
| 2 No unexplained abbreviation | | |
| 3 No regex | | |
| 4 Named commands | | |
| 5 Short sentences | | |
| 6 One idea per paragraph | | |
| 9 Links work | | |
| 10 Plain words | | |

- Questions the reviewer could not answer from the doc alone:
- Result: PASS / FAIL
- Reasons (required for FAIL; list the failed check numbers):

## Part B: diff review (numbers and claims)

- Old commit:            New commit:
- Reviewer (may be the same as Part A):

| Number in old text | Old place (line) | New place (line) | Same value and meaning? |
|---|---|---|---|

| Claim whose wording changed | Old wording (short) | New wording (short) | Strength unchanged? (verb, limitation, evidence label) |
|---|---|---|---|

- Numbers missing from the new text: (must be 0, or each listed with the place it moved to outside the doc)
- Result: PASS / FAIL
