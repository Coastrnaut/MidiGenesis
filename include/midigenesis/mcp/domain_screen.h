#pragma once
// MG-1956: the bounded-domain screen of the tools a role is offered, with the parameter domains of the registered Q9
// rule (docs/lab/research-review-audit/agents-1210b/q9-q11/q9-rule-v2.md section 9, the 9d tool screen). Each
// parameter's domain comes from the tool's strict input schema as the role is offered it; the combinations are the
// full product up to 100,000 elements, otherwise a pairwise covering design whose size is stated; each combination is
// run through the tool's own handler, offline, and every output goes to a collision check the caller supplies. Every
// collision and every failed call is reported; none is capped, merged or dropped. The registered 9c matcher and the
// reference list R are research inputs that are not in the repository; until they are, a caller plugs in its own check
// and the report says so. Deterministic for a screen seed, no provider, no network, Qt-free.
// Contract: specs/1956-mg-1956-mcp-and-role-tools-system-measure/contracts/domain-screen.md.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"

namespace mg::mcp {

inline constexpr std::uint64_t kScreenProductLimit = 100000;  // full product up to this many combinations
inline constexpr std::int64_t kScreenEnumerateWidth = 128;    // integer ranges (and step counts) enumerated in full
inline constexpr int kScreenEvenPoints = 16;                  // evenly spaced points of a wide parameter
inline constexpr int kScreenSeededPoints = 16;                // seeded points of a wide parameter
inline constexpr int kScreenSeeds = 32;                       // seeds per range (declared, then control)
inline constexpr int kScreenRedraws = 1000;                   // redraws for a distinct seeded point
inline constexpr const char* kScreenStatement =
    "Bounded-domain screen (q9-rule-v2 section 9 domains) with the caller's collision check; a pass says only that "
    "this check flagged none of the outputs. Continuous or unbounded parameters are never covered exhaustively.";

enum class SeedRange { None, Declared, Control };
const char* seedRangeName(SeedRange r);

struct DomainValue {
    Json value;            // the argument value (unused when absent)
    bool absent = false;   // an optional parameter left out (the tool's own default applies)
    SeedRange range = SeedRange::None;
};

struct ParameterDomain {
    std::string name;
    std::string kind;      // boolean, enum, integer, number, seed, uncovered
    bool required = false;
    bool covered = true;   // false: text, list, object or unbounded; never claimed
    bool exhaustive = true;
    std::vector<DomainValue> values;  // in a fixed order; an optional parameter ends with "absent"
    std::vector<std::string> notes;   // shortfalls, an unused default, why not covered
};

struct DomainOptions {
    std::uint64_t screenSeed = 0;
    std::int64_t seedBase = 0;  // declared seeds seedBase..+31, control seeds +32..+63
    std::string tool;           // the seeded points also depend on the tool and parameter names
};

// One parameter's domain by the section 9 table.
ParameterDomain buildDomain(const std::string& name, const Json& schema, bool required, const DomainOptions& options);
// Every parameter of an object input schema, in the schema's property order (sorted names).
std::vector<ParameterDomain> buildDomains(const Json& inputSchema, const DomainOptions& options);

struct CombinationSet {
    std::string mode;               // "full_product" or "pairwise"
    std::uint64_t productSize = 0;  // saturates at UINT64_MAX
    std::vector<std::vector<std::size_t>> rows;  // one value index per parameter
    std::uint64_t size() const { return rows.size(); }
};

// The full product when it has at most `limit` elements, otherwise a deterministic pairwise covering design.
CombinationSet buildCombinations(const std::vector<ParameterDomain>& domains, std::uint64_t limit = kScreenProductLimit);
// The arguments of one row (absent values left out) and the seed range it comes from (control wins over declared).
Json argumentsFor(const std::vector<ParameterDomain>& domains, const std::vector<std::size_t>& row);
SeedRange rangeOf(const std::vector<ParameterDomain>& domains, const std::vector<std::size_t>& row);

struct Collision {
    std::string tool;
    Json arguments;
    SeedRange range = SeedRange::None;
    std::string reason;
};
struct FailedCall {
    std::string tool;
    Json arguments;
    SeedRange range = SeedRange::None;
    std::string content;
};
struct ToolScreen {
    std::string tool;
    std::vector<ParameterDomain> domains;
    CombinationSet combinations;
    std::string refused;  // non-empty: a required parameter is not covered, so the tool was not run
};
struct ScreenReport {
    std::uint64_t screenSeed = 0;
    std::vector<ToolScreen> tools;
    std::vector<Collision> collisions;
    std::vector<FailedCall> failedCalls;
    std::uint64_t declaredCollisions = 0;  // includes collisions of tools with no seed parameter
    std::uint64_t controlCollisions = 0;
    std::string verdict;  // "pass", "fail" (a collision or failed call) or "incomplete" (a tool refused)
    std::string statement = kScreenStatement;
    Json toJson() const;
};

// Returns a reason when the output collides; std::nullopt otherwise.
using CollisionCheck = std::function<std::optional<std::string>(const std::string& tool, const Json& arguments, const ai::ToolOutcome& output)>;

struct ScreenOptions {
    std::uint64_t screenSeed = 0;
    std::int64_t seedBase = 0;
    std::uint64_t limit = kScreenProductLimit;
};

ScreenReport screenTools(const std::vector<ai::ClientTool>& tools, const CollisionCheck& check, const ScreenOptions& options = {});

}  // namespace mg::mcp
