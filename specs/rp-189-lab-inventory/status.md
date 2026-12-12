# Proposed status of the eight items (research, 2026-12-12)

Outputs: `docs/lab/idea-inventory/lab-dispositions.tsv` and `lab-dispositions.md` (research/clean-b); batch 1 on the
local branch `research/clean-research-b1`. The ledger is not edited here; the lead or the ledger helper records these.

| Item | Proposed status | Reason |
|---|---|---|
| RP-189 | partial | Every research-owned file (2,939) has its class, readers and a disposition. After the merges research has 22 living documents: under 40 in total, but 3 over the target of 19 in the acceptance line (the 3 additions are the Mac channel, history-words/README and the new orchestration page). Frozen and registration paths are in no merge list or batch. The parked records (documentation-modernization) are kept. No spec file is copied. Note: reviews.md items 21-22 are carried to RP-223. |
| RP-484 | pass | The inventory lists bytes, commit date, class (by reason), readers. Folder readers keep files ("read through its folder"); 0/0 is never treated as orphaned. Blob ids are not listed: the path and the commit ids stated in the summary identify each blob. |
| RP-295 | partial | Counts at named commits (6ffe60140, 130dbf97c) are given. The guide twins wait on engineering (all read by code). The paper README rewrite is a merge-wave task (RP-223). |
| RP-302 | pass | lab-dispositions.md has the index of the retired one-off studies with their location on research/paper. |
| RP-223 | pending | The waves are defined (batches 1-4, then 14 merge groups). Batch 1 is prepared, not merged. Each wave still needs the governance/docs check through the build token and the lead's gate. |
| RP-290 | pending (ask-owner) | 12 reference pages have no code reader; their home (docs/ or the parked manual) is owner question 2. |
| RP-323 | pending (ask-owner) | Paper inputs are placed by the merge groups. The five-protocol rule is owner question 4 (decide.md card 12, option A). The prompt-kit and MG-621 finding closes (already merged 2026-12-10). The prompt-kit files stay on main because code reads them. |
| RP-757 | partial | The backup finding closes (PM standing rule). The PDF is owner question 3. Generated views stay tracked (option B parked with the documentation work). The header convention, baseline refresh and artifact manifest stay open as research chores. |

## Batch 1 check (T010)

Branch `research/clean-research-b1`, commit `d06275ad1` on `6ffe60140` (local, not pushed): 94 deletions under
`docs/lab/research-review-audit/` (top level), 1.21 MB; 137 mentions re-pointed in 24 research docs. Residual scan
on the branch: 0 Markdown links and 0 plain mentions of a deleted path left, outside the ledger's `split.src`
locators and the MG-1099, RP-189 and RP-237 path inventories. The 5 commits main gained since (`a09800579`) touch
none of these files and add no mention of them.
