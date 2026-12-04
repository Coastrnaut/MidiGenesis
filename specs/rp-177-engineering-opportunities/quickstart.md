# Quickstart: validating RP-177

Run in `C:/GIT/MidiGenesis/.claude/worktrees/research-paper`.

1. Theme files exist, each with at least 4 candidates:
   `grep -c "^## [A-D]-[0-9]" docs/lab/eng-support/opportunities-{a,b,c,d}.md` -> each >= 4.
2. Merged file passes the checker:
   `python -I docs/lab/eng-support/tools/check_opportunities.py docs/lab/eng-support/opportunities.md` -> exit 0,
   prints counts (new directions >= 12, handoff 8, 0 errors).
3. Dedup spot check: pick any 3 directions; search their keywords in `docs/lab/round6/ledger-proposal.json`; the
   nearest R6 ids found are listed in the dedup table with a verdict.
4. Code-gap spot check: open three `path:line` references; the line shows the stated gap.
5. Source spot check: open three cited cached PDFs at the locator; the stated finding is present.
6. Checklists: `grep -c "\- \[ \]" specs/rp-177-engineering-opportunities/checklists/*.md` -> 0 each.
