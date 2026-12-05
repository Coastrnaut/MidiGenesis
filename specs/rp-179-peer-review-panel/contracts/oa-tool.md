# Contract: docs/lab/paper/tools/oa.py

```
python -I tools/oa.py --who <reviewer> search "<query>" [--filter F] [--per-page N] [--select fields]
python -I tools/oa.py --who <reviewer> cites <OpenAlexWorkId> [--sort publication_date:desc] [--per-page N] [--page P]
python -I tools/oa.py --who <reviewer> get <W-id | doi:... | arxiv-doi>
python -I tools/oa.py budget        # pass total and per-reviewer totals from the log, no request
python -I tools/oa.py selftest      # refusal rules on fake headers, no request
```
- Runs from docs/lab/paper. Prints compact JSON results (id, doi, title, year, venue, type, cited_by_count,
  open-access url, abstract when asked with --abstract) to stdout.
- Exit 0 ok, 2 refused (budget), 3 HTTP or network error.
- Before a paid call (search, cites) it refuses when pass total >= 0.60, reviewer total >= 0.10 (lead and verifiers
  share 0.10), or the last seen daily remaining <= 0.03. After each call it logs one CallRecord.
- The key is read from C:/GIT/MidiGenesis/openalex_key at call time; never printed, logged or put in a URL.
