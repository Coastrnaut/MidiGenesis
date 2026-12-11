# Data model: Docs CI job

## Input allowlist (`manual/_env/inputs.txt`)
- One path prefix per line. Always refused, even if listed: `out/`, `.claude/`, any path holding `holdout`, credential
  files.

## Independence scan list (`manual/_env/independence-scan.txt`)
- One path or plain pattern of the form "every file named X" or "everything under Y/" per line.

## Independence rules (`manual/_env/independence-words.txt`)
- Rule kind (`starts-with` or `contains`) and the plain text: starts-with `manual/`, starts-with `manual\`,
  contains `}/manual/`, contains `_env/docs.py`, contains `docs-ci`.

## Allowed mention (`manual/_env/independence-allowed.txt`)
- file, the exact line text, reason.

## Finding
- check (`warning`, `rule`, `ref`, `input`, `independence`), file, line or record id, plain message.

## Budget measure
- commit, fixture (`real`, `synthetic-2000`, `synthetic-10000`), record count, cold seconds, warm seconds, peak MiB,
  verdict (`within budget` or `over budget, review`).
