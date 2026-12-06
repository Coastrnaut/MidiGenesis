# Contract: failure taxonomy and fault locator (MG-763, R6-094)

Header `include/midigenesis/orchestration/autonomy_faults.h`, namespace `mg::orch`, mg_core (Qt-free). The published
table lives in docs/lab/engineering/rounds/round6/contracts/autonomy-failure-taxonomy.md (byte-equal to `failureCodes()`).

```cpp
inline constexpr const char* kTaxonomyVersion = "mg-763/1";
struct FailureCode { std::string code, family, meaning, locationKind, repairTarget; };
const std::vector<FailureCode>& failureCodes();
std::string taxonomyHash();                       // sha256 of the canonical table JSON
struct FaultLocation { std::string kind; std::string track, section; int fromBar = 0, toBar = 0; std::string seamA, seamB; };
struct TaxonomyFault { std::string code; FaultLocation where; std::string repairTarget, source, rawCode; Json toJson() const; };
class TaxonomyLocator : public FaultLocator {     // name() "taxonomy"
public:
    explicit TaxonomyLocator(const Composition* song = nullptr);
    std::vector<TaxonomyFault> locateAll(const LoopEvaluation&, const Composition&) const;  // FR-003/004 order
    std::optional<LocatedFault> locate(const LoopEvaluation&) override;                     // first repairable
};
std::optional<TaxonomyFault> classifyStep(const LoopStep&);           // process family or unclassified
std::vector<TaxonomyFault> classifyAlbum(const Json& albumChecks);   // album family
std::map<std::string, int> countFaults(const LoopRun&, const std::vector<TaxonomyFault>& located);
```

| code | family | location kind | repair target |
|---|---|---|---|
| auto.music.tempo | music | section | tempo |
| auto.music.metre | music | song | plan |
| auto.music.key | music | song | plan |
| auto.music.length | music | song | plan |
| auto.music.sections | music | section | section |
| auto.music.chord_fit | music | track_bars | track_bars |
| auto.music.register_collision | music | track_bars | track_bars |
| auto.music.recurrence | music | track_bars | track_bars |
| auto.music.seam | music | section | none (held-out guard) |
| auto.music.located | music | track_bars | track_bars |
| auto.album.palette | album | album_track | track |
| auto.album.duplicate | album | album_track | track |
| auto.album.motif_coverage | album | album_track | track |
| auto.album.relation | album | album_seam | track |
| auto.process.provider_refusal | process | run | none |
| auto.process.malformed_reply | process | run | none |
| auto.process.lint_failure | process | run | none |
| auto.process.timeout | process | run | none |
| auto.process.budget_stop | process | run | none |
| auto.process.lock_refusal | process | run | none |
| auto.process.stale_revision | process | run | none |
| auto.process.no_candidate | process | run | none |
| auto.process.recheck_refusal | process | run | none |
| unclassified | unclassified | run | none |

That is 24 codes (10 music, 4 album, 9 process, 1 unclassified). Seam faults are reported and counted, never repaired
(seam metrics are E29 held-out guards). Decision-log `locate` steps carry `fault.code`, `fault.where`.
