# Quickstart: validating RP-183

1. `python -I out/rp183/check_docs.py docs/lab/eng-support/theory-definitions` → prints `OK` (every fenced JSON block
   parses; each of the 10 entries has Definition, Sources, Disagreements and Example parts; the 7 hard-negative labels
   are present; no quote over 15 words is flagged by the quote scan).
2. `git diff --stat <base>..HEAD` lists only `docs/lab/eng-support/theory-definitions/` and
   `specs/rp-183-theory-definitions-input/`.
3. `grep -c "\- \[ \]" specs/rp-183-theory-definitions-input/checklists/*.md` gives 0 for each file.
