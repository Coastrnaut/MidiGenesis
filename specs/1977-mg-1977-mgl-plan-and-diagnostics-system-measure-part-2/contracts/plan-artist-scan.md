# Contract: plan artist-name scan (MG-1977)

```cpp
namespace mg::orch {
inline constexpr const char* kPlanArtistReferenceCode = "plan.artist_reference";
const std::vector<std::string>& planImitationPhrases();          // the six phrases of FR-004, lower case
std::vector<std::string> artistDenyListFromText(std::string_view text);
struct ArtistHit { int line = 0; std::string matched; bool phrase = false; };
std::vector<ArtistHit> scanPlanForArtists(std::string_view planText, const std::vector<std::string>& denyList);
}
```

- Hits are in line order, then in position order within a line; one hit per match.
- `checkLlmPlanReply`: every hit adds a refusal reason `plan.artist_reference`, where `line N`, message
  `the plan names a listed artist, band or song or asks for an imitation ('<matched>')`; the result is not ok.
- `PlanCheckOptions::artistDenyList` (default empty) carries the list; `SongSessionPlanner::setArtistDenyList(list)` sets
  it for every check of the planner's attempts.
