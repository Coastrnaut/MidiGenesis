# Data model: MG-330 Composer session bridge

No schema change. The record lives in the checkpoint draft bundle (`mg.studio.drafts/1`, key `composer.session`);
candidates are revisions on draft branches (MG-329).

| Entity | Fields | Rules |
|---|---|---|
| SessionRecord (`mg.composer.session/1`) | origin (brief/plan), genre (<= 64), duration_seconds (0..100000), seed, max_steps (0..10000), provider_calls (0..10000), provider_mode (<= 256), status (<= 32), base_token (<= 256), note (<= 2000), tasks[], proposals[] | tasks <= 64, proposals <= 64; unknown schema -> ws.session.schema; bad field -> ws.session.field; too many -> ws.session.limit |
| SessionTask | role (<= 64), status | queued, running, waiting_review, done, skipped, failed, interrupted |
| SessionProposalRecord | id, role (<= 64), summary (<= 2000), status, base_token, candidate_revision (rev id or null), candidate_hash, candidate_branch | approvable iff status staged/restaged and candidate present |

Transitions: running -> (finished) persisted; reopened -> running/queued tasks become interrupted; restored proposal ->
applied (others staged become withdrawn) | rejected (candidate kept).
