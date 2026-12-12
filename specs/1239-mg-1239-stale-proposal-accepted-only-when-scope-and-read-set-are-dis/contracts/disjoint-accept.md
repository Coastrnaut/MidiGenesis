# Contract: disjoint acceptance (mg::ws, stale_proposal.h)

- `Result<Composition> placeOnHead(const Composition& head, const edit::ScopedProposal& p)`: head with the scope
  tracks' notes starting in [begin, end) replaced by the proposal's; a scope track missing on the head ->
  `ws.proposal.context_stale`.
- `Result<DisjointAccept> acceptIfDisjoint(WorkspaceService&, const edit::ScopedProposal&, const ProposalContext&,
  std::string_view branch, const Actor&)`:
  - context token not the proposal's -> `ws.proposal.base`;
  - head token == base token -> acceptScopedProposal; check `not_needed`;
  - context findings -> `ws.proposal.context_stale` ("context changed since <rev>: chords bars 9-12");
  - added semantic findings -> `ws.proposal.semantic` ("<kind> bar <n> tracks <names>; ...");
  - else commit (kind manual_edit, base token = head token, declared scope = proposal scope, reason "scoped
    regeneration placed from <base> onto <head>"); check `passed`, findings 0.
  Nothing is stored on any refusal.
- `Json semanticCheckJson(const SemanticCheck&)`: `{"status", "findings", "rules", "base_revision", "head_revision"}`.
