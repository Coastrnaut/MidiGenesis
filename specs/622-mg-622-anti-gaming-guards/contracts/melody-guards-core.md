# Contract: core melody guards (mg::evo, Qt-free)

```cpp
inline constexpr const char* kMelodyGuardsVersion = "mg.melody_guards.v1";
enum class GuardLevel { Reject, Alarm };
enum class GuardMeasure { IntervalEntropy, StepwiseRatio, RangeSemitones, NoteCountRatio };
struct GuardBand { std::string id; GuardMeasure measure; bool ceiling; double bound; GuardLevel level; bool songScope; std::string source; };
struct GuardObjective { analysis::Objective objective; std::string source; };
const std::vector<GuardBand>& defaultGuardBands();
const std::vector<GuardObjective>& defaultGuardObjectives();
struct MelodyMeasures { std::size_t notes, intervals, moving; double stepwise, intervalEntropy; int rangeSemitones; bool known; };
MelodyMeasures measureMelodyLine(const std::vector<Note>& line);      // line sorted by start, one note per onset
std::vector<Note> regionLine(const Track& t, Tick from, Tick to);     // [from,to), highest note per onset
bool isMelodicRole(TrackRole r);                                      // Lead, Winds, Brass
struct GuardRegion { std::size_t track; Tick from, to; std::string label; };
struct GuardFinding { std::string band, code; GuardLevel level; std::string scope; double value, bound; std::string message; };
struct GuardReport { bool passed = true; std::vector<GuardFinding> findings; std::vector<std::pair<std::string, MelodyMeasures>> measures; };
GuardReport checkRegionGuards(const Composition& after, const Composition& before, const std::vector<GuardRegion>& regions, const std::vector<GuardBand>& bands = defaultGuardBands());
GuardReport checkSongGuards(const std::vector<analysis::MetricValue>& metrics, const std::vector<GuardBand>& bands = defaultGuardBands());
std::vector<analysis::Objective> withGuardObjectives(std::vector<analysis::Objective> user, bool enabled);
std::vector<std::string> newHardFindings(const GuardReport& start, const GuardReport& now);  // band ids in now not in start
struct GuardedRanked { analysis::RankedCandidate ranked; GuardReport guard; std::optional<bool> gatePassed; bool eligible; std::size_t rank; };
struct GuardedRanking { analysis::RankingResult library; std::vector<GuardedRanked> ranked; };
Result<GuardedRanking> rankWithGuards(const std::vector<analysis::RankCandidate>& c, const std::vector<std::optional<bool>>& gatePassed,
                                      analysis::RankingOptions o, bool guards, bool requireGate);
```

Invariants: deterministic; guards=false and requireGate=false give `ranked` in exactly the library order; findings
ordered by band table order then scope order.
