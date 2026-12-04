# MG-388 Candidate promotion: research notes

Round 3 research note (one file per feature). Source S871 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-12-01 as a read-only page fetch. S652 (content addressing)
and S656 (branch creation) were registered earlier and also inform this feature. Claims are paraphrased. Nothing was
downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S871 | Pro Git 5.3, Maintaining a Project | Working in Topic Branches; Determining What Is Introduced; Integrating Contributed Work | Contributed work is tried in a topic branch; the maintainer reviews only what it introduces against the common ancestor and merges into the stable line after review. | A candidate stays on its draft branch; promotion names it as an alternative or stages a three-way patch from the common ancestor; the target changes only on the person's acceptance. | Applying candidates to main directly; two-way overwrite; copying the candidate. | `core.workspace_candidate_promotion_standalone`; `test_studio_promotion` |
| S652 | Pro Git 10.2, Git Objects | Object Storage | Content-addressed objects keep their identity when referenced, not copied. | The alternative's head is the very candidate version; an accepted patch keeps it as merge parent. | Copying content into a new version. | candidate hash equal before and after |

## Design summary

- `WorkspaceService::promoteCandidate`: one save - alternative branch at the candidate, optional version name,
  `promote` decision (base = candidate's first parent, result = candidate) and a `candidate.promoted` record naming the
  candidate, its content hash and an optional MG-363 record (verified to name the same version and content).
- `stagePromotion` / `commitPromotion` (mg_core): candidate verified, MG-384 three-way merge into the target (nothing
  written), acceptance through `DocumentBridge::promote` (kind merge, candidate as second parent, `promote` decision
  whose rationale names the candidate hash, MG-382 origin guard).
- Studio: Edit > Promote candidate... (list with role and provider; keep as alternative or stage and accept).

## Limitations

- Conflicting staged patches are resolved with the existing merge dialog (Merge from branch), not inside the promotion
  flow.
- A "candidate" is any assistant-authored version on a non-main branch; no quality judgment is implied by promotion.
