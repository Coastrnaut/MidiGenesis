# MG-507 Candidate branch promotion: research notes

Round 3 research note (one file per feature). Source S900 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-12-01 as a read-only page fetch. Claims are paraphrased.
Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S900 | git-branch (Git reference manual) | DESCRIPTION; OPTIONS -f/--force | Creating a branch at a start point only adds a name; it does not switch branches or change HEAD or the working tree, and an existing name is not changed without force. | Keeping a selected candidate adds one alternative whose head is the candidate version and changes nothing else; a free name is suggested and a taken name refused. | Copy content into a new version; move an existing name. | `core.candidate_branch_promotion_standalone`; `test_candidate_decisions_panel` |

## Design summary

- Selection (version id or MG-363 record hash) resolved and verified against the content identity the person saw.
- Save through the existing MG-388 `promoteCandidate` (one transaction); a receipt reports main's token before and after.
- Origin of every alternative derived from the durable `candidate.promoted` record and the MG-363 record, re-verified.

## Limitations

- The comparison browser (MG-497) is built concurrently; this feature offers a selection API and its own panel entry.
- Promotion implies no quality judgment; symbolic metrics stay separate from taste.
