# Data model: RP-202

## Lemma
L-number | premises (P ids) | claim | argument | cite (file:line) | fixture class(es) | RT verdict (non-writer) | RT cite

## Premise
P-number | statement | source cite or "not stated in v6.5" | evidence owner (lead / RP-190 / owner)

## Fixture row
class (one of ten) | §21 item 3 fixtures mapped | evidence required | lemma(s) | log path, commit, sha256 | sends (must be
0) | amounts integer micro-USD (yes/no) | reviewer | verdict (OPEN/PASS/FAIL) | missing piece

State: OPEN -> PASS (log committed, hash equal, 0 sends, integer amounts, expected behaviour, non-writer) or FAIL.
