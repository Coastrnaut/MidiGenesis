#pragma once
// MCP permissions (MG-196). Contract: specs/196-mg-196-mcp-permissions/contracts/permissions.md.
// Every tool belongs to one class by the capabilities it declares (closed set): read only, candidate write, project mutation,
// export. A call runs only when every capability it declares is granted (server policy, narrowed by a per-session restriction
// when the call names a restricted session). Default grants are read only; candidate.write and export.render are granted by the
// user when starting the server (midigenesis_mcp --grant CAP); project.mutate only by the embedding application. There is no
// shell, process, file-system, network or credential capability to grant. Every call is recorded in a bounded audit (tool,
// class, capabilities, decision, outcome, duration), never with arguments, results or secrets. Toolservice layer: no Qt, no I/O.
#include <cstddef>
#include <cstdint>
#include <deque>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::mcp {

struct ToolSpec;
class ToolRegistry;

// Granted without any user action: audit.read, catalog.read, mgl.read, score.read, workspace.session.
const std::vector<std::string>& defaultGrants();
// Grantable by the user on the server command line: candidate.write, export.render.
const std::vector<std::string>& launchGrantable();

class PermissionPolicy {
public:
    PermissionPolicy();  // default grants only
    // User grant at launch. Refusals: mcp.permission.unknown_capability (outside the closed set, which never contains shell,
    // file, network or credential capabilities), mcp.permission.not_grantable (closed-set capability not grantable at launch).
    Status grantFromLaunch(std::string_view capability);
    // Embedding application grant: any capability of the closed set (mcp.permission.unknown_capability otherwise).
    Status grant(std::string_view capability);
    void revoke(std::string_view capability);
    bool granted(std::string_view capability) const;
    std::vector<std::string> grants() const;  // sorted
    // Capabilities of `capabilities` not granted here, narrowed by `restriction` when given (sorted, empty = allowed).
    std::vector<std::string> missing(const std::vector<std::string>& capabilities, const std::set<std::string, std::less<>>* restriction = nullptr) const;

private:
    std::set<std::string, std::less<>> granted_;
};

struct AuditEntry {
    std::uint64_t seq = 0;
    std::string tool;        // registered name, or the requested name clipped to 64 bytes for unknown tools
    std::string sideEffect;  // read_only | candidate_write | project_mutation | export | "" (unknown tool)
    std::vector<std::string> capabilities;
    std::string decision;    // allowed | denied | unknown_tool | throttled (MG-199 quotas)
    std::string outcome;     // ok | error | not_run
    std::int64_t durationMs = 0;
};

class AuditLog {
public:
    static constexpr std::size_t kDefaultCapacity = 256;
    explicit AuditLog(std::size_t capacity = kDefaultCapacity) : capacity_(capacity == 0 ? 1 : capacity) {}
    void record(AuditEntry e);  // assigns seq; drops the oldest entry when full
    const std::deque<AuditEntry>& entries() const { return entries_; }
    std::uint64_t total() const { return next_ - 1; }
    std::size_t capacity() const { return capacity_; }
    Json toJson(std::size_t lastN) const;  // newest last

private:
    std::size_t capacity_;
    std::uint64_t next_ = 1;
    std::deque<AuditEntry> entries_;
};

void registerPermissionTools(ToolRegistry& r);  // permissions.status (read only, audit.read)

}  // namespace mg::mcp
