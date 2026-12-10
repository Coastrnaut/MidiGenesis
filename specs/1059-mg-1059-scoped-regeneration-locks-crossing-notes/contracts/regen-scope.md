# Contract: scoped regeneration (MG-1059)

## include/midigenesis/generators/edit.h (namespace mg::edit)
- `enum class StrategyOrigin { Explicit, Recorded, RoleDefault };` `const char* strategyOriginName(StrategyOrigin)`
  -> `explicit` | `recorded` | `role_default`.
- `Result<ResolvedStrategy> resolveStoredStrategy(const Track&, const std::string& explicitStrategy,
  const gen::GeneratorRegistry&)` - errors `regen.unknown_strategy`, `regen.unknown_stored_strategy`.
- `bool isEngineSentinel(const std::string&)` - true for exactly `import` and `pipeline` (FR-009a, research rulings
  2026-12-10 section 21): such a track resolves like one with no recorded engine, to the role default (Drums ->
  `drums_rock`, Bass -> `bass_root_fifth`, any other role -> `contour_arch`), with `ResolvedStrategy::trackOrigin` set
  and `text()` = "<id> (role default (track origin: <sentinel>))".
- `Result<RegenReport> regenerateRegion(Composition& c, const RegenSpec&)` - on any error `c` is unchanged; never
  commits; collision and clip rules of spec FR-004; post-check of FR-003.
- `Status checkScopedResult(const Composition& before, const Composition& after, const RegenScope&,
  const std::vector<StableId>& extraProtected = {})` - `regen.lock_violation` / `regen.outside_scope`, message ends
  with the MG-1054 location text of the first offending note.
- `std::string canonicalEventHash(const Composition&, const std::vector<StableId>& tracks = {})` - lowercase sha256;
  empty list = every track; note ids excluded.
- `Result<ScopedProposal> proposeRegeneration(const Composition& base, std::string baseToken, const RegenSpec&)`.
- `Result<ScopedProposal> makeScopedProposal(const Composition& base, std::string baseToken, Composition result,
  RegenScope scope, std::vector<StableId> extraProtected = {})`.
- `std::size_t inScopeDifference(const ScopedProposal& a, const ScopedProposal& b)` - same base and scope required
  (else 0 and no claim); no ranking.

## include/midigenesis/workspace/scoped_accept.h (namespace mg::ws)
- `ChangeRequest scopedChangeRequest(const edit::ScopedProposal&, std::string branch, const RevisionEnvelope& head,
  std::string reason)` - baseToken = proposal token, proposed = head envelope with the result score,
  declaredScope = {tracks, begin, end}, scope text `regen T<id,...> [begin,end)`.
- `Result<CommitResult> acceptScopedProposal(WorkspaceService&, const edit::ScopedProposal&, std::string_view branch,
  const Actor&)` - stale refusals keep the code `ws.service.stale` and append "; regenerate on the current version".

## Test driver (tests/core_standalone/regen_scope/RegenScopeOracle.cmake)
`cmake -DTOOL=<mg_core_tests> -DSMF=<mg_oracle_smf> -DWORK=<dir> -DGOLDEN=<boundary_golden.txt> -P ...` - runs the
product case writer, then the oracle on each file; prints `regen scope oracle: OK <n> files` or names the differing
tuple and exits 1.
