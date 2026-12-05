# Contract: review2/fact-audit-<slice>.json

{ "slice": "A".."E", "auditor": "fact-audit-<slice>", "date", "sections": [...], "lines": [start, end],
  "entries": [FactCheckEntry], "totals": {verified, wrong, unverifiable} }
Rules: every number, attributed finding and code statement in the slice gets one entry; code checked with
`git show f30c9b8d:<path>`; results checked against committed files under docs/lab/paper/exp or the files the manuscript
names; no reruns, no network except open-access reading of a cited work when the claim files lack the finding.
