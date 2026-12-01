#pragma once
// Role catalog view (MG-467). Contract: specs/467-mg-467-role-catalog-view/contracts/role-catalog.md.
// A read model of the 20 built-in role contracts (MG-218) with the capabilities the product actually implements: task
// kinds of the durable plan (MG-358), the staged coordinator stage (MG-212), provider use and curated tool count
// (MG-361). "Runnable" means an existing workflow dispatches the role; the others are "contract only". For a chosen
// stored source - a durable orchestration session (MG-359/360) or the studio's composer-session record (MG-330) - each
// role gets one status: available, assigned, skipped, completed (or contract only), with exact task counts per stored
// state. A source that cannot be read gives "unknown" for every role, never a guess. Reading uses one store snapshot
// and writes nothing; nothing here starts, queues or sends work. Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"

namespace mg::orch {

struct RoleCapability {
    bool proposesChanges = false;
    bool mayUseProvider = false;
    std::vector<std::string> taskKinds;           // durable-plan task kinds performed by the role, kind order
    std::optional<std::string> coordinatorStage;  // staged coordinator stage name, when the coordinator runs the role
    std::size_t toolCount = 0;                    // curated MCP tools a provider may be offered (MG-361)
    bool runnable = false;                        // task kind or coordinator stage
};
RoleCapability roleCapability(const RoleProfile& profile);
// "proposes changes; may consult a model provider (7 curated tools); runs durable tasks: harmony" style line.
std::string capabilityText(const RoleCapability& c);

enum class RoleCatalogStatus { Available, Assigned, Skipped, Completed, ContractOnly, Unknown };
std::string_view roleCatalogStatusWord(RoleCatalogStatus s);  // available | assigned | skipped | completed | contract only | unknown

// Neutral input: one stored task of a source.
struct RoleWorkItem {
    std::string role;
    std::string state;  // MG-357 state name (queued ... uncertain) or "skipped"; MG-330 words are mapped first
    std::string id;     // task id or plan key
};
// One item per task: role = the task's current assignment role (row role when unassigned), state = MG-357 name, or
// "skipped" when the stored row status is skipped.
std::vector<RoleWorkItem> roleWorkFromSession(const SessionView& session);
// One item per task of the composer-session record: queued, running, waiting_review, failed, interrupted keep their
// meaning (waiting_review -> waiting_approval); approved, done -> succeeded; skipped -> skipped; any other word ->
// "unknown status" (counted as open).
std::vector<RoleWorkItem> roleWorkFromComposerSession(const ws::SessionRecord& record);

enum class RoleCatalogSourceKind { None, Session, ComposerSession };
struct RoleCatalogSource {
    RoleCatalogSourceKind kind = RoleCatalogSourceKind::None;
    std::optional<ws::SessionId> session;  // Session only
    std::string label;                     // "No session" | "Session <id> (guided, active, 2026-...)" | "Composer session (...)"
    ws::UtcTime createdAt;
};

struct RoleCatalogEntry {
    std::string id, title, stage;
    std::vector<std::string> responsibilities, outputs, inputs, limits;
    RoleCapability capability;
    RoleCatalogStatus status = RoleCatalogStatus::Available;
    std::vector<std::pair<std::string, std::size_t>> counts;  // state word -> tasks, lifecycle order (unknown last)
    std::size_t total = 0;
    std::string countsText() const;  // "1 running, 2 succeeded of 3" | "no task"
    std::string line() const;        // "<symbol> <title> - <word> (<counts>)"
    std::string detail() const;      // contract and capability text, multi-line
};

struct RoleCatalog {
    RoleCatalogSource source;
    std::vector<RoleCatalogEntry> entries;                    // the 20 roles, contract order
    std::vector<std::pair<std::string, std::size_t>> unknownRoles;  // tasks whose role is not a built-in role
    std::string problemCode, problemMessage;                  // set when the source could not be read
    const RoleCatalogEntry* find(std::string_view role) const;
    std::size_t countWithStatus(RoleCatalogStatus s) const;
    std::string text() const;  // source line, one line per role, unknown roles, problem
};

// `work == nullptr`: no session (capabilities only, statuses available / contract only).
RoleCatalog buildRoleCatalog(const std::vector<RoleWorkItem>* work, RoleCatalogSource source = {});
// Every status unknown; the problem named.
RoleCatalog failedRoleCatalog(RoleCatalogSource source, std::string code, std::string message);

// "No session", then the stored durable sessions newest first, then the composer session when the latest checkpoint of
// `branch` holds one. Read-only. Errors: ws.store.*, service errors.
Result<std::vector<RoleCatalogSource>> roleCatalogSources(ws::WorkspaceService& service, std::string_view branch = "main");
// The catalog of `source` (one read snapshot); load errors give failedRoleCatalog, never a guess.
RoleCatalog roleCatalogFor(ws::WorkspaceService& service, const RoleCatalogSource& source, std::string_view branch = "main");

}  // namespace mg::orch
