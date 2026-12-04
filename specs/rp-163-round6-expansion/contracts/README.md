# Contract: Round 6 expansion artefacts (RP-163)

Producer: `python -I docs/lab/round6/tools/build_proposal.py`. Checker: `python -I docs/lab/round6/tools/validate_round6.py`.

| Artefact | Contract |
|---|---|
| ledger-proposal.json | > 60 features; schema parity with a Round 5 pending record; every feature cost offline, blocker null, real_validation not_applicable, no owner-run wording; DAG; batches <= 6 build + 2 doc, disjoint files |
| experiments-r6.md | one entry per experiment, 16 fields, cost class offline, owned 1:1 by an experiment feature |
| prompts.md | one section per feature in id order, nine brief headings, eight Spec Kit prompts in skill order |
| round6-plan.md | names Round 6 evidence release, Full autonomy, Scriptable studio CLI, R6-061; section per theme with six fields; maps every gapped reason; summary counts equal the proposal |
| Studio CLI rule | every kind=experiment feature has R6-061 among its transitive predecessors |
| Theme rule | every theme in the rendered `themes` map has >= 1 feature |
| Spot-check | 10 DOIs (first per block, topped up from base tables) resolve at Crossref (DataCite fallback) with matching first author and year |
| ledger.json | RP-163 entry, same keys as RP-162, status implemented_awaiting_review |

Pass: validator prints `errors: 0` and exits 0; scratch checks print OK; spot-check 10/10 or every mismatch fixed or
reported.
