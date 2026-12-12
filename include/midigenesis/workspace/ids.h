#pragma once
// Stable workspace identity (MG-318). Contract: specs/318-mg-318-stable-workspace-identity/contracts/identity-api.md;
// decision: docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("Identity, hashing and authorization").
// Typed RFC 9562 version-7 UUIDs printed as "<prefix>_<lowercase 8-4-4-4-12>". IDs are minted once and never derived
// from names, titles, paths or content, so they survive rename, reopen, export/import and concurrent sessions. They are
// unique identifiers, never authorization: holding an ID grants nothing. Part of mg_core: no Qt, no network.
#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/hash.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

enum class IdKind : std::uint8_t { Workspace, Branch, Revision, Session, Task, Attempt, Candidate, Proposal, Decision, Event, Checkpoint,
                                  Budget, ProviderAttempt };  // MG-485
// "wsp", "brn", "rev", "ses", "tsk", "att", "cnd", "prp", "dec", "evt", "chk", "bdg" (provider budget), "pat" (provider attempt).
std::string_view idPrefix(IdKind k);
std::optional<IdKind> idKindFromPrefix(std::string_view prefix);

struct Uuid {
    std::array<std::uint8_t, 16> bytes{};
    // Lowercase 8-4-4-4-12.
    std::string toString() const;
    // 36 characters, hex in either case. Errors: ws.id.length, ws.id.syntax, ws.id.nil (nil or max),
    // ws.id.version (not 7), ws.id.variant (not RFC 9562 "10").
    static Result<Uuid> parse(std::string_view text);
    std::int64_t unixMillis() const;  // the 48-bit timestamp of a version-7 UUID
    auto operator<=>(const Uuid&) const = default;
};

template <IdKind K>
class Id {
public:
    static constexpr IdKind kind = K;
    Id() = default;  // null: not valid for storage
    explicit Id(const Uuid& u) : u_(u) {}
    bool isNull() const { return u_ == Uuid{}; }
    const Uuid& uuid() const { return u_; }
    std::string str() const { return std::string(idPrefix(K)) + "_" + u_.toString(); }
    // Errors: ws.id.prefix (missing/unknown prefix), ws.id.kind (another kind's prefix), and Uuid::parse errors.
    static Result<Id> parse(std::string_view text);
    auto operator<=>(const Id&) const = default;

private:
    Uuid u_{};
};

using WorkspaceId = Id<IdKind::Workspace>;
using BranchId = Id<IdKind::Branch>;
using RevisionId = Id<IdKind::Revision>;
using SessionId = Id<IdKind::Session>;
using TaskId = Id<IdKind::Task>;
using AttemptId = Id<IdKind::Attempt>;
using CandidateId = Id<IdKind::Candidate>;
using ProposalId = Id<IdKind::Proposal>;
using DecisionId = Id<IdKind::Decision>;
using EventId = Id<IdKind::Event>;
using CheckpointId = Id<IdKind::Checkpoint>;
using BudgetId = Id<IdKind::Budget>;                    // MG-485 provider budget
using ProviderAttemptId = Id<IdKind::ProviderAttempt>;  // MG-485 provider attempt

struct AnyId {
    IdKind kind = IdKind::Workspace;
    Uuid uuid;
};
// "<prefix>_<uuid>" with a known lowercase prefix. Errors: ws.id.prefix and Uuid::parse errors.
Result<AnyId> parseAnyId(std::string_view text);

template <IdKind K>
Result<Id<K>> Id<K>::parse(std::string_view text) {
    auto any = parseAnyId(text);
    if (!any.ok()) return any.error();
    if (any->kind != K)
        return Result<Id<K>>::fail("ws.id.kind", "identifier is a '" + std::string(idPrefix(any->kind)) + "' id, expected '" +
                                                     std::string(idPrefix(K)) + "'");
    return Id<K>(any->uuid);
}

// Thread-safe generator of strictly increasing version-7 UUIDs. If the clock stalls or goes backwards, the previous
// value's 74 random bits are incremented (carry into the timestamp on overflow), RFC 9562 section 6.2.
class IdGenerator {
public:
    using Clock = std::function<std::int64_t()>;                         // Unix milliseconds
    using Random = std::function<bool(std::uint8_t* out, std::size_t n)>;  // false = no randomness available
    IdGenerator();  // system clock + std::random_device
    IdGenerator(Clock clock, Random random);
    IdGenerator(const IdGenerator&) = delete;
    IdGenerator& operator=(const IdGenerator&) = delete;

    // Error: ws.id.random_unavailable.
    Result<Uuid> nextUuid();
    template <IdKind K>
    Result<Id<K>> next() {
        auto u = nextUuid();
        if (!u.ok()) return u.error();
        return Id<K>(u.value());
    }

private:
    Clock clock_;
    Random random_;
    std::mutex mutex_;
    Uuid last_{};
};

// Process-wide default generator.
IdGenerator& processIdGenerator();

// MG-883: the seed of the identifier stream of a pinned studio run (--seed and --clock on a project). Ordinal 0 (no
// stored event at the pinned clock yet) keeps the seed, so first runs mint what they always minted; every other
// ordinal gives a distinct, repeatable seed, so a repeated pinned run never re-mints an earlier run's identifiers.
std::uint64_t pinnedRunSeed(std::uint64_t seed, std::uint64_t ordinal);

// ---------------- project identity ----------------
inline constexpr const char* kIdentitySchema = "mg.workspace.identity/1";
inline constexpr std::size_t kMaxTitleBytes = 256;

struct ProjectIdentity {
    WorkspaceId id;
    UtcTime createdAt;
    std::string title;  // display name only; never part of the identity
};

// Title 1..256 bytes without control characters (error ws.identity.title).
Result<ProjectIdentity> newProjectIdentity(IdGenerator& gen, std::string title);
Result<ProjectIdentity> renamed(const ProjectIdentity& p, std::string title);  // id and createdAt unchanged
Json identityToJson(const ProjectIdentity& p);  // {"createdAt","id","schema","title"}
// Errors: ws.identity.schema, ws.identity.title, ws.id.*, ws.time.*.
Result<ProjectIdentity> identityFromJson(const Json& j);

// v1 project-file carrier: Composition::metadata["workspace.projectId"] = WorkspaceId text.
inline constexpr const char* kProjectIdMetadataKey = "workspace.projectId";
void stampProjectId(Composition& c, const WorkspaceId& id);
// nullopt when absent; error when present but malformed.
Result<std::optional<WorkspaceId>> projectIdOf(const Composition& c);

}  // namespace mg::ws

template <>
struct std::hash<mg::ws::Uuid> {
    std::size_t operator()(const mg::ws::Uuid& u) const noexcept {
        // FNV-1a over the 16 bytes (MG-1026: shared helper, project basis)
        const std::uint64_t h = mg::fnv1a64Update(
            mg::kMgFnvBasis, std::string_view(reinterpret_cast<const char*>(u.bytes.data()), u.bytes.size()));
        return static_cast<std::size_t>(h);
    }
};
template <mg::ws::IdKind K>
struct std::hash<mg::ws::Id<K>> {
    std::size_t operator()(const mg::ws::Id<K>& id) const noexcept { return std::hash<mg::ws::Uuid>{}(id.uuid()); }
};
