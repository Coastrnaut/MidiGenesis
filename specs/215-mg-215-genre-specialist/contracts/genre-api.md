# Contract: genre specialist API (MG-215)

Header `include/midigenesis/orchestration/genre_specialist.h`, namespace `mg::orch`, mg_core (Qt-free).

```cpp
inline constexpr const char* kGenreSpecialistRole = "genre_specialist";
inline constexpr std::size_t kMaxGenreCandidates = 8, kMaxGenreRanking = 5;

std::optional<std::string> artistReference(const std::string& text);
std::vector<GenreMatch> rankGenreProfiles(const Snapshot&);
GenreReview analyseGenre(const Snapshot&, const GenreOptions& = {}, const RoleContext& = {});
Json genreReviewToJson(const GenreReview&);
GenreResult proposeGenre(const Snapshot&, const GenreRequest&, const RoleContext& = {});
ChangeRequest genreProposal(const Snapshot&, const GenreCandidate&);
```

Review errors: `orch.genre.unknown_profile`, `orch.genre.artist_reference`, `orch.genre.bad_exception`,
`orch.genre.no_profile` (empty catalog only). Proposal errors: `orch.genre.bad_request`, `orch.genre.artist_reference`,
`orch.genre.infeasible`.

Guarantees: deterministic; catalog profiles only; every exception visible with target, reason, owner and origin;
excepted targets never adapted; every candidate dry-run with the MG-202 lock invariant; tempo candidates keep every
note; engine candidates change only their track; nothing is applied without MG-202 approval.
