# dr-s02 missing and partly-done ideas

Source: docs/lab/round6/ledger-proposal.json at f91f77541 (read in full, lines 1-12147).
No row in this slice has status `missing`. Four rows are `partly done`: each is a ledgered Round 6 id that is still
pending at the pin, while code for it already exists in the Round 7 `mg_evidence` tool or in the repository.

## Evidence pipeline and paper build

- R-IDEA-40224 (MG-786, MG-789, MG-790, MG-791, MG-795): orchestrator, journal, self-check, bundle and clean-room.
  tools/evidence holds journal, bundle and cleanroom code, but the five ids have no pass record. They can be recorded
  once the pipeline has run end to end.
- R-IDEA-40225 (MG-796, MG-821, MG-824, MG-820): lineage, tables, drift check and the claim table with Holm computed
  once per family. The claims and tables code exists. Recording waits on complete claim families from the evidence
  runs.
- R-IDEA-40227 (MG-825, MG-823, MG-826): E26, the reproduce step and the evidence-pack assembly. The release code
  exists. They depend on the evidence runs, so they are deferred.

## Operator documentation

- R-IDEA-40249 (MG-810, MG-814): the r6-* Claude Code skills and the desktop-app walkthrough are in the tree but
  are not recorded. The next gate can record them if their acceptance holds.

## Superseded

- R-IDEA-40261: host CPU-load and GPU sampling in the performance runners was dropped in R6-288 (MG-864) because it
  needs operating-system APIs. The guides record the drop.
