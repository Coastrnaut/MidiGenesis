# Contract: workspace identity API (namespace `mg::ws`, Qt-free)

```cpp
// utc_time.h
struct UtcTime { std::int64_t ms = 0; auto operator<=>(const UtcTime&) const = default; };
inline constexpr std::int64_t kMaxUtcMs = 253402300799999;
std::string formatUtc(UtcTime t);                 // "YYYY-MM-DDTHH:MM:SS.mmmZ"; precondition 0 <= ms <= kMaxUtcMs
Result<UtcTime> parseUtc(std::string_view text);   // exact form only; errors ws.time.*
UtcTime utcNow();                                  // system clock, clamped to range

// ids.h
enum class IdKind : std::uint8_t { Workspace, Branch, Revision, Session, Task, Attempt, Candidate, Proposal,
                                   Decision, Event, Checkpoint };
std::string_view idPrefix(IdKind k);               // "wsp", "brn", ...
struct Uuid {
    std::array<std::uint8_t, 16> bytes{};
    std::string toString() const;                  // lowercase 8-4-4-4-12
    static Result<Uuid> parse(std::string_view t); // 36 chars, case-insensitive; v7 + RFC variant; not nil/max
    std::int64_t unixMillis() const;               // top 48 bits
    auto operator<=>(const Uuid&) const = default;
};
template <IdKind K> class Id {
public:
    static constexpr IdKind kind = K;
    Id() = default;                                // null
    explicit Id(Uuid u);
    bool isNull() const;
    const Uuid& uuid() const;
    std::string str() const;                       // "<prefix>_<uuid>"
    static Result<Id> parse(std::string_view text);// errors ws.id.*; other kind's prefix -> ws.id.kind
    auto operator<=>(const Id&) const = default;
};
using WorkspaceId = Id<IdKind::Workspace>; /* BranchId RevisionId SessionId TaskId AttemptId CandidateId
ProposalId DecisionId EventId CheckpointId */
struct AnyId { IdKind kind; Uuid uuid; };
Result<AnyId> parseAnyId(std::string_view text);

class IdGenerator {
public:
    using Clock = std::function<std::int64_t()>;                        // Unix ms
    using Random = std::function<bool(std::uint8_t* out, std::size_t n)>; // false = failure
    IdGenerator();                                                      // system clock + std::random_device
    IdGenerator(Clock clock, Random random);
    Result<Uuid> nextUuid();                                            // thread-safe, strictly increasing
    template <IdKind K> Result<Id<K>> next();
};
IdGenerator& processIdGenerator();

struct ProjectIdentity { WorkspaceId id; UtcTime createdAt; std::string title; };
inline constexpr const char* kIdentitySchema = "mg.workspace.identity/1";
inline constexpr std::size_t kMaxTitleBytes = 256;
Result<ProjectIdentity> newProjectIdentity(IdGenerator& gen, std::string title);
Result<ProjectIdentity> renamed(const ProjectIdentity& p, std::string title);  // id/createdAt unchanged
Json identityToJson(const ProjectIdentity& p);
Result<ProjectIdentity> identityFromJson(const Json& j);

inline constexpr const char* kProjectIdMetadataKey = "workspace.projectId";
void stampProjectId(Composition& c, const WorkspaceId& id);
Result<std::optional<WorkspaceId>> projectIdOf(const Composition& c);
```

`std::hash` specialisations are provided for `Uuid` and every `Id<K>`.
