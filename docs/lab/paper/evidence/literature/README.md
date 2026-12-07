# Literature evidence records: authoritative input of the paper

**Status: current and authoritative.** `../../tools/integrate.py` reads these records to write the evidence register, the claim-evidence matrix, the bibliography, the assertion outline, the counterarguments and the screening and search logs. Do not edit those derived files by hand; edit the records here and rerun the tool. Engineering's `mg_repo_check` also reads `C13.json`, `C15.json` and `C16.json`. Files stay at these paths because tools load them by name pattern.

| Files | Content | Read by |
|---|---|---|
| `C01.json` .. `C20.json` | one worker record per claim: reasons, evidence links, verdicts | `integrate.py`, `build_sources.py`, `mg_repo_check` (C13, C15, C16) |
| `redteam-C##.json`, `redteam-C##-R#.json` | the opposing (red-team) literature review per claim, and follow-up rounds | kept as the record; the answers to them are in each claim record (`redteam_response`), which `integrate.py` reads for the red-team register |
| `review-*.json` | independent review rounds, in load order (round 2 .. 16, rereviews; rounds 15 and 16 are the two referee waves) | `integrate.py`, in the order given by `review_order` |
| `search-log-C##.jsonl`, `screening-C##.csv` | the search log and the screening decisions per claim | `integrate.py` (merged into `../../search-log.jsonl` and `../../screening.csv`) |
| `search-log-redteam-*.jsonl`, `screening-redteam-*.csv` | the same for the red-team reviews | kept as the record |
| `candidates/scout-*` | the scout searches by topic, including searches that found nothing (kept as negative results) | kept as the record |
| `WORKER-BRIEF.md` | the brief given to the claim workers | - |

All reviews here are simulated, AI-assisted passes. The source PDFs are not in this repository; records cite DOIs, arXiv ids and official URLs.
