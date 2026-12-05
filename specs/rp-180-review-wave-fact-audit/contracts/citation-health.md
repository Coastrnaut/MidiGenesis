# Contract: tools/citation_health.py and review2/citation-health.{json,md}

`python -I tools/citation_health.py [--no-network] [--max-vor-searches N]` from docs/lab/paper.
- Reads sources.json (works, used_in verdicts); every network call goes through tools/oa.py --pass review2 --who lead.
- Caches raw results in out/rp180/health-cache.json (gitignored) so a rerun spends nothing.
- Writes review2/citation-health.json (data-model CitationHealthRow + summary) and .md (summary tables: retracted,
  version of record found / needs check, recent citing seeds per claim, coverage gaps, spend).
- Stops paid calls on any refusal and records the uncovered works.
