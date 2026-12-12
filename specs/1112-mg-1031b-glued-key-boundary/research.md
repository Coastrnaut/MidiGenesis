# Research: MG-1031b

## R1 Which prefixes may precede a glued key
- Decision: GitHub, AWS, Slack keys after any byte; generic `sk-` after `-` or `_` as well as today's boundary.
- Rationale: repository search (2026-12-10, `git grep -P`, tracked files): glued third-party forms 0 lines; generic `sk-`
  after `-`/`_` 0 lines; generic `sk-` after a letter or digit 28 lines in 17 files (`task-and-proposal-command`,
  `risk-full-and-access-fail`, test names such as `mask-connect-bearer-upper`).
- Alternatives: also generic `sk-` after letters (rejected: 28 false positives); only `-`/`_` for every family (rejected:
  `tokenghp_...` would still leak, and the distinctive families have 0 false positives).

## R2 Linear time
- Decision: per family, remember the end of the last failed scan; a later start before that end in the same run is
  skipped (its body would end at the same place and be shorter, so it fails too).
- Rationale: `xoxa-` repeated or `_sk-` repeated would otherwise rescan the whole run from each start (quadratic).

## R3 Stage
- Decision: second stage only (ext), after `boundaryPass`; the first stage equals the retired passes (MG-1031 FR-004).
