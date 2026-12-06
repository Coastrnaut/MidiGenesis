# Data model: MG-688
- Proposal record (event payload `mg.studio.proposal/1`): id (candidate revision id), role, task (<= 2000 bytes), base_revision, candidate_branch, candidate_hash, tool, state (staged|accepted|rejected), at (UTC), reason (reject, optional), accepted_revision (accept).
- Event kinds: `studio.proposal.staged`, `studio.proposal.accepted`, `studio.proposal.rejected`; latest event per id gives the state.
- Tool-loop event line (`--events`, stderr): {"event":"tool_loop","iteration","tool","executed","is_error","note"}.
