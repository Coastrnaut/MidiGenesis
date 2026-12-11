# Quickstart checks: RP-236

1. Read the proposed text; every round word found is either in the kept-names list or absent. Expected: 0 live uses.
2. Count bullets in the current section and the proposed text. Expected: same count.
3. Compare each dated owner quote. Expected: word for word.
4. Look for a test pattern in the proposed text. Expected: none.
5. Draft commit message contains O-18:14 and O-18:15 verbatim. Expected: yes.
6. `git status --short` shows CLAUDE.md unchanged. Expected: yes.
