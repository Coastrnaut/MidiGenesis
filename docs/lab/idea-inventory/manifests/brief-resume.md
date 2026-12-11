# Resumable reader addendum (owner 14:16 EST 2026-12-11)

- Your slice manifest is docs/lab/idea-inventory/manifests/<slice>.tsv (order, path, blob at pin f91f77541). Read the files in that order.
- After each file is fully read, append its coverage and receipt rows and its ideas, then overwrite parts/<slice>/checkpoint.txt with one line: `last_fully_read <path>:<last line>  next <n>`.
- On start, if parts/<slice>/ already exists, resume: keep the rows for files listed in checkpoint.txt and coverage.tsv as fully read, delete any rows for a file after the checkpoint (it was half read), and restart at the next manifest entry from line 1. A half-read file earns no credit.
- Do not commit; the lead's checkpoint loop commits and pushes parts/ every 10 minutes.
