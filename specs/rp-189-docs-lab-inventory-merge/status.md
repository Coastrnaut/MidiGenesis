# Status: RP-189 docs/lab inventory and merge plan

2026-12-10 (EST), research agent. Walk commit `23c675bff2ca2ea24a11fde3973211ce7db58757`. Nothing moved, renamed,
deleted or edited outside the two output folders; not committed (the research lead commits).

Outputs: `docs/lab/research-review-audit/rp-189/inventory.tsv` (1,422 rows), `registration-paths.txt` (25 + 10),
`merge-map.md`.

Quickstart results:
1. Listing count 1,422 = inventory rows 1,422.
2. Protected rows (registered or parked) not keep-protected: 0.
3. Rows with an empty target: 0.
4. `git status --short`: only `docs/lab/research-review-audit/rp-189/`, `docs/lab/research-review-audit/rp-233/` and the
   two spec folders are new from this agent (other agents' untracked folders untouched).

Analyze findings applied before implement: F1 (action values engineering-decides/owner-decides added to spec Terms),
F2 (FR-004 aligned to a9 Q3-Q15).

Implement corrections: the helper first matched readers by a base name unique only among in-scope files (overcounting
`exp/stats.py` against `scripts/experiments/stats.py`); fixed to require a base name unique in the whole repository. The
registration recomputation first skipped object keys inside `*frozen.json`; fixed to count keys as repath.cpp does
(16 -> 25 paths; no in-scope change). Research data and script files outside `docs/lab/paper/` set to
retire-after-X06 per research.md D4.

Blocked: T015 (owner answers a9 §5 open questions), T016 (engineering's MG-1099 count).
The helper scripts were throw-away and kept outside the repository (no new Python in the repo).

Converge: 1 LOW finding (research `.py` rows carried topic targets, against the spec edge case); T017 appended and
done (52 rows set to target none, retire-after-X06; merge 949, retire 267). RP-233 converge: 0 findings.
