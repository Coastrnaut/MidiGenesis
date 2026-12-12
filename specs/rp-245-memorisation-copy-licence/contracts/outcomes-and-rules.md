# Contract: outcome file and rules file

## RP-245-outcomes.tsv
- UTF-8, LF, tab-separated, 4 columns, header line plus 16 data lines, one per child finding.
- Every `row_key` matches a ledger finding of RP-372..RP-375; no other keys.
- `outcome` in {closed, proposed, reopened, owner}; `evidence` never empty.

## RP-245-memorisation-copy-licence.md
- Title line and one line on what the rules apply to.
- 5-25 numbered rules, each with `Why:` and `From:`.
- Sections `Checklist items` and `Prompt guidance` (the latter only if a rule concerns prompts or briefs).
- No row tables, no source quote over 15 words, under 8 KB.
