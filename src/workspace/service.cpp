// Workspace service (MG-322). See include/midigenesis/workspace/service.h and
// specs/322-mg-322-workspace-service-api/contracts/service-api.md.
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/chart_project.h"

#include "midigenesis/core/region_locks.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/core/section_place.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/revision_provenance.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/storage_budget.h"

#ifndef MIDIGENESIS_VERSION
#define MIDIGENESIS_VERSION "0.0.0"
#endif

namespace mg::ws {

namespace {

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}

bool hasControl(std::string_view s) {
    return std::any_of(s.begin(), s.end(), [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == 0x7f; });
}

Status checkActor(const Actor& a) {
    if (a.kind == ActorKind::Agent) {
        if (a.role.empty() || a.role.size() > 24 ||
            !std::all_of(a.role.begin(), a.role.end(), [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
            }))
            return Status::fail("ws.service.text", "agent role must be 1..24 characters [a-z0-9_-]");
    }
    return okStatus();
}

bool isRestoreKind(ChangeKind k) { return k == ChangeKind::Restore || k == ChangeKind::Undo || k == ChangeKind::Redo; }

RevisionToken tokenOf(const RevisionRecord& r) { return RevisionToken{r.sequence, r.envelopeHash}; }

Result<BranchRecord> findBranch(StoreReader& rd, std::string_view nameOrId) {
    auto all = rd.branches();
    if (!all.ok()) return all.error();
    for (const auto& b : all.value())
        if (b.name == nameOrId || b.id.str() == nameOrId) return b;
    return fail<BranchRecord>("ws.service.branch", "no branch named '" + std::string(nameOrId) + "'");
}

Result<RevisionRecord> findRevision(StoreReader& rd, const RevisionId& id) {
    auto r = rd.revision(id);
    if (!r.ok()) return r.error();
    if (!r.value()) return fail<RevisionRecord>("ws.service.revision", "no revision " + id.str());
    return *r.value();
}

Result<RevisionRecord> headOf(StoreReader& rd, const BranchRecord& b) {
    if (!b.head) return fail<RevisionRecord>("ws.service.revision", "branch '" + b.name + "' has no head");
    return findRevision(rd, *b.head);
}

// Verified decode of a stored version; a damaged component is reported as the blob error that found it.
Result<RevisionEnvelope> loadEnvelope(StoreReader& rd, const RevisionRecord& r) {
    const BlobStore& blobs = rd.blobs();
    std::optional<Error> blobError;
    auto bytes = blobs.get(r.envelopeHash, BlobKind::Envelope);
    if (!bytes.ok()) return bytes.error();
    auto env = decodeEnvelope(bytes.value(), [&](const std::string& h) -> std::optional<std::string> {
        auto g = blobs.get(h);
        if (g.ok()) return g.value();
        if (!blobError) blobError = g.error();
        return std::nullopt;
    });
    if (!env.ok() && blobError) return *blobError;
    return env;
}

std::string eventPayload(const std::string& actorLabel, std::initializer_list<std::pair<const char*, Json>> fields) {
    Json j = Json::object();
    j["actor"] = actorLabel;
    for (const auto& [k, v] : fields) j[k] = v;
    return j.dump();
}

std::string eventPayload(const Actor& a, std::initializer_list<std::pair<const char*, Json>> fields) { return eventPayload(a.label(), fields); }

Result<RevisionId> parseRevision(std::string_view text) { return RevisionId::parse(text); }

std::string_view actorKindName(ActorKind k) {
    switch (k) {
        case ActorKind::User: return "user";
        case ActorKind::Agent: return "agent";
        case ActorKind::System: return "system";
    }
    return "user";
}

// ---------------- MG-379 durable undo/redo stacks ----------------
// Each version's commit record carries "history": the undo and redo stack tops after it (references to the versions
// that pushed those nodes) and the node it pushed itself ({"value","next","depth"}). Nodes are immutable and shared, so
// a stack is a persistent linked list and any head's state is read with a constant number of lookups.
struct UndoNode {
    RevisionId value;
    std::optional<RevisionId> next;
    std::uint64_t depth = 0;
};
struct UndoHistory {
    std::optional<RevisionId> undo, redo;
    std::optional<UndoNode> push;
};

std::optional<RevisionId> optRevision(const Json& j) {
    if (!j.isString()) return std::nullopt;
    auto r = RevisionId::parse(j.asString());
    if (!r.ok()) return std::nullopt;
    return r.value();
}

// The single commit record of a version, or nothing (the initial version). Several records: ws.service.metadata.
Result<std::optional<Json>> commitRecord(StoreReader& rd, const RevisionId& id) {
    using R = Result<std::optional<Json>>;
    auto events = rd.eventsFor(id.str());
    if (!events.ok()) return events.error();
    std::optional<Json> out;
    for (const auto& e : events.value()) {
        if (e.kind != "revision.committed") continue;
        if (out) return R::fail("ws.service.metadata", "several commit records for " + id.str());
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j->isObject()) return R::fail("ws.service.metadata", "unreadable commit record for " + id.str());
        out = std::move(j).take();
    }
    return R(std::move(out));
}

// MG-4447: the run whose own line `b` is, from its branch.created event ("" when it has no mark).
Result<std::string> runMarkOf(StoreReader& rd, const BranchRecord& b) {
    auto events = rd.eventsFor(b.id.str());
    if (!events.ok()) return events.error();
    for (const auto& e : events.value()) {
        if (e.kind != "branch.created") continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j->isObject()) return Result<std::string>::fail("ws.service.metadata", "unreadable branch record for " + b.id.str());
        const Json& p = j.value();
        return std::string(p.contains("run") ? p["run"].asString() : "");
    }
    return std::string();
}

// MG-5313: the run mark of the line that a run writes its song on, read before the write. A branch gets it when it is made and keeps it, and a
// damaged event read inside a write would stop the write, so the paid answer would be lost. One thread, as long as it lives.
thread_local std::optional<std::pair<std::string, std::string>> runMarkBefore;  // branch id, run
struct RunMarkRead {
    RunMarkRead(WorkspaceStore& store, const ChangeRequest& req) {
        runMarkBefore.reset();
        if (!req.ownRun) return;
        auto rd = store.read();
        if (!rd.ok()) return;
        const auto b = findBranch(*rd.value(), req.branch);
        if (!b.ok()) return;
        if (auto run = runMarkOf(*rd.value(), b.value()); run.ok()) runMarkBefore.emplace(b->id.str(), std::move(run).take());
    }
    ~RunMarkRead() { runMarkBefore.reset(); }
};

// MG-4447: only the person's own run marks a line; a script, an agent, the system or a file import never does.
Status checkRunMark(const Actor& caller, const std::string& runId) {
    if (caller.kind != ActorKind::User || caller.nonInteractive || caller.fileImport)
        return Status::fail("ws.service.not_permitted", "only the person's run in the studio makes its own draft line");
    if (runId.empty() || runId.size() > 64 || hasControl(runId))
        return Status::fail("ws.service.own_run", "a run id is 1..64 bytes without control characters");
    return okStatus();
}

Result<UndoHistory> historyOf(StoreReader& rd, const RevisionId& id) {
    using R = Result<UndoHistory>;
    auto rec = commitRecord(rd, id);
    if (!rec.ok()) return rec.error();
    UndoHistory h;
    if (!rec.value() || !(*rec.value())["history"].isObject()) return h;  // initial version or saved before MG-379
    const Json& hj = (*rec.value())["history"];
    h.undo = optRevision(hj["undo"]);
    h.redo = optRevision(hj["redo"]);
    if (hj["push"].isObject()) {
        auto v = optRevision(hj["push"]["value"]);
        const auto depth = hj["push"]["depth"].asInt(0);
        if (!v || depth < 1) return R::fail("ws.service.metadata", "damaged undo record of " + id.str());
        h.push = UndoNode{*v, optRevision(hj["push"]["next"]), static_cast<std::uint64_t>(depth)};
    }
    return h;
}

Result<UndoNode> undoNodeOf(StoreReader& rd, const RevisionId& creator) {
    auto h = historyOf(rd, creator);
    if (!h.ok()) return h.error();
    if (!h->push) return Result<UndoNode>::fail("ws.service.metadata", "undo record of " + creator.str() + " is missing");
    return *h->push;
}

// The history a branch sees at its head: empty at the fork point (the head was committed on another branch).
Result<UndoHistory> branchHistory(StoreReader& rd, const BranchRecord& b, const RevisionRecord& head) {
    if (head.branch != b.id) return UndoHistory{};
    return historyOf(rd, head.id);
}

Result<std::uint64_t> depthOf(StoreReader& rd, const std::optional<RevisionId>& ref) {
    if (!ref) return std::uint64_t{0};
    auto n = undoNodeOf(rd, *ref);
    if (!n.ok()) return n.error();
    return n->depth;
}

Json refJson(const std::optional<RevisionId>& r) { return r ? Json(r->str()) : Json(); }

// ---------------- MG-380 named versions ----------------
std::string asciiLower(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool validUtf8(std::string_view s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        std::size_t len = 0;
        std::uint32_t cp = 0;
        if (c < 0x80) {
            ++i;
            continue;
        } else if ((c & 0xE0) == 0xC0) {
            len = 2;
            cp = c & 0x1F;
        } else if ((c & 0xF0) == 0xE0) {
            len = 3;
            cp = c & 0x0F;
        } else if ((c & 0xF8) == 0xF0) {
            len = 4;
            cp = c & 0x07;
        } else {
            return false;
        }
        if (i + len > s.size()) return false;
        for (std::size_t k = 1; k < len; ++k) {
            const auto cc = static_cast<unsigned char>(s[i + k]);
            if ((cc & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (cc & 0x3F);
        }
        if ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800) || (len == 4 && (cp < 0x10000 || cp > 0x10FFFF)) ||
            (cp >= 0xD800 && cp <= 0xDFFF))
            return false;
        i += len;
    }
    return true;
}

// Active names of one snapshot: fold of the naming events in order.
Result<std::vector<NamedVersion>> activeNames(StoreReader& rd, const WorkspaceId& workspace) {
    using R = Result<std::vector<NamedVersion>>;
    auto events = rd.eventsFor(workspace.str());
    if (!events.ok()) return events.error();
    std::vector<NamedVersion> out;
    for (const auto& e : events.value()) {
        if (e.kind != "version.named" && e.kind != "version.unnamed") continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j->isObject()) return R::fail("ws.service.metadata", "unreadable naming record " + e.id.str());
        const std::string name = j.value()["name"].asString();
        const std::string key = asciiLower(name);
        auto it = std::find_if(out.begin(), out.end(), [&](const NamedVersion& n) { return asciiLower(n.name) == key; });
        if (e.kind == "version.unnamed") {
            if (it != out.end()) out.erase(it);
            continue;
        }
        auto rev = RevisionId::parse(j.value()["revision"].asString());
        if (!rev.ok()) return R::fail("ws.service.metadata", "naming record " + e.id.str() + " names no version");
        if (it != out.end()) out.erase(it);  // never written by the service (it refuses reuse); latest wins if damaged
        out.push_back({name, rev.value(), j.value()["envelope_hash"].asString(), j.value()["actor"].asString(), e.createdAt, e.id});
    }
    return out;
}

bool startsWithKeyPrefix(std::string_view s) {
    return s.size() >= 3 && (s[0] == 's' || s[0] == 'S') && (s[1] == 'k' || s[1] == 'K') && s[2] == '-';
}

}  // namespace

// MG-1226: public helpers (declared in service.h).
std::string_view cliDriverName(CliDriver d) {
    switch (d) {
        case CliDriver::Person: return "person";
        case CliDriver::Script: return "script";
        case CliDriver::AgentSession: return "agent_session";
    }
    return "script";
}

const char* lockOverrideAuthor(CliDriver d) {
    switch (d) {
        case CliDriver::Person: return kLockOverrideAuthor;
        case CliDriver::Script: return kLockOverrideScriptAuthor;
        case CliDriver::AgentSession: return kLockOverrideAgentSessionAuthor;
    }
    return kLockOverrideScriptAuthor;
}

bool isLockOverrideAuthor(std::string_view author) {
    return author == kLockOverrideAuthor || author == kLockOverrideScriptAuthor || author == kLockOverrideAgentSessionAuthor;
}

std::string Actor::label() const {
    switch (kind) {
        case ActorKind::User: return fileImport ? kImportAuthor : "user";
        case ActorKind::Agent: return "agent:" + role;
        case ActorKind::System: return "system";
    }
    return "user";
}

std::string_view changeKindName(ChangeKind k) {
    switch (k) {
        case ChangeKind::ManualEdit: return "manual_edit";
        case ChangeKind::LockChange: return "lock_change";
        case ChangeKind::MglCompile: return "mgl_compile";
        case ChangeKind::Undo: return "undo";
        case ChangeKind::Redo: return "redo";
        case ChangeKind::Restore: return "restore";
        case ChangeKind::AgentPatch: return "agent_patch";
        case ChangeKind::Merge: return "merge";
        case ChangeKind::Approval: return "approval";
        case ChangeKind::Constraints: return "constraints";
    }
    return "manual_edit";
}

std::optional<ChangeKind> changeKindFromName(std::string_view name) {
    for (ChangeKind k : {ChangeKind::ManualEdit, ChangeKind::LockChange, ChangeKind::MglCompile, ChangeKind::Undo, ChangeKind::Redo,
                         ChangeKind::Restore, ChangeKind::AgentPatch, ChangeKind::Merge, ChangeKind::Approval, ChangeKind::Constraints})
        if (changeKindName(k) == name) return k;
    return std::nullopt;
}

Status validateProviderRef(const ProviderRef& p) {
    auto bad = [](std::string m) { return Status::fail("ws.service.provider", std::move(m)); };
    if (p.profile.empty() || p.profile.size() > kMaxProviderProfileBytes) return bad("provider profile must be 1..64 characters");
    for (char c : p.profile)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == ':' || c == '-'))
            return bad("provider profile allows letters, digits and . _ : - only");
    if (p.model.empty() || p.model.size() > kMaxProviderModelBytes) return bad("model label must be 1..128 characters");
    for (char c : p.model) {
        const auto u = static_cast<unsigned char>(c);
        if (u <= 0x20 || u >= 0x7f || c == '@' || c == '\\') return bad("model label allows printable ASCII without spaces, @ or backslash");
    }
    if (startsWithKeyPrefix(p.profile) || startsWithKeyPrefix(p.model)) return bad("provider labels must not look like keys");
    return okStatus();
}

Status validatePlanOrigin(const PlanOrigin& o) {
    auto bad = [](std::string m) { return Status::fail("ws.service.plan_origin", std::move(m)); };
    if (o.auditId < 1) return bad("the plan's audit id must be a positive whole number");
    if (o.model.empty() || o.model.size() > kMaxProviderModelBytes) return bad("the plan's model label must be 1..128 characters");
    for (char c : o.model) {
        const auto u = static_cast<unsigned char>(c);
        if (u <= 0x20 || u >= 0x7f || c == '@' || c == '\\') return bad("the plan's model label allows printable ASCII without spaces, @ or backslash");
    }
    if (startsWithKeyPrefix(o.model)) return bad("the plan's model label must not look like a key");
    return okStatus();
}

struct WorkspaceService::Prepared {
    BranchRecord branch;
    RevisionRecord head;
    EncodedEnvelope encoded;
    bool noop = false;
    // MG-379: the node this version pushes and the stack tops after it (self = the new version).
    UndoNode push;
    std::optional<RevisionId> undoTop, redoTop;
    bool undoSelf = false, redoSelf = false;
    bool lockOverride = false;  // RP-179 C07-R3: a non-interactive caller cleared a lock with the override flag
    std::string draftHash;      // MG-2887: content hash of the named draft (set only with ChangeRequest::draftSource)
};

namespace {

// `work` is one whole write. When it fails at a damaged part of the song file, and the song's own events are damaged, it is done once more with
// what could be read of them before the write. The failed write has stored nothing.
template <class Work>
auto writeWithDamagedEvents(WorkspaceStore& store, const WorkspaceId& workspace, bool onlyOpened, const Work& work) {
    auto r = work();
    if (r.ok() || r.error().code != "ws.store.corrupt") return r;
    const DamagedEventsRead before(store, workspace);
    return before.damaged() && (before.opened() || !onlyOpened) ? work() : r;
}

// MG-4303: the proposed score with every private mark it must keep, or nothing when it is right as it is. A role, an assistant
// or an accepted answer of an AI may neither drop a mark nor change marked music (private.marks_changed, private.part).
Result<std::optional<Composition>> keepMarks(StoreReader& rd, const WorkspaceId& workspace, const ChangeRequest& req, const Actor& caller,
                                             const Composition& base, const std::vector<RevisionRecord>& parents) {
    using R = Result<std::optional<Composition>>;
    const Composition& proposed = req.proposed.score;
    const bool agent = caller.kind == ActorKind::Agent;
    bool fromAi = agent || req.kind == ChangeKind::Approval || req.provider || req.planOrigin;
    std::vector<Composition> others;
    for (const auto& p : parents) {
        fromAi = fromAi || p.author.rfind("agent:", 0) == 0;
        auto env = loadEnvelope(rd, p);
        if (!env.ok()) return env.error();
        if (hasPrivateMarks(env->score)) others.push_back(std::move(env->score));
    }
    if (!fromAi && !hasPrivateMarks(base) && others.empty()) return R(std::nullopt);
    KeepPrivateMarks options;
    if (fromAi) {
        const PresentPrivateMarks present = presentPrivateMarks(rd, workspace);
        if (present.fault) return *present.fault;
        options.removed = present.removed;
        options.usedNumbers = present.highestNumber;
        PrivateMarks guarded = joinPrivateMarks(privateMarksOf(base), present.marks);
        std::erase_if(guarded.marks, [&](const PrivateMark& m) {
            return std::find(present.removed.begin(), present.removed.end(), m.id) != present.removed.end();
        });
        if (guarded.state == PrivateState::Unreadable)
            return R::fail("private.unreadable", "the private marks of this song can't be read, so nothing from an AI is taken over");
        if (agent) {
            for (const auto& id : missingPrivateMarks(base, proposed))
                if (std::find(options.removed.begin(), options.removed.end(), id) == options.removed.end())
                    return R::fail("private.marks_changed", "this change would remove or shrink the private mark " + id);
        }
        if (const auto parts = changedPrivateParts(guarded, base, proposed); !parts.empty())
            return R::fail("private.part", "this change comes from an AI and would change a private part (" + parts.front() + ")");
        if (!hasPrivateMarks(base) && others.empty() && !hasPrivateMarks(proposed)) return R(std::nullopt);
    }
    options.rebuilt = req.kind == ChangeKind::MglCompile || caller.fileImport;
    options.usedNumbers = std::max(options.usedNumbers, highestPrivateMarkNumber(privateMarksOf(base).marks));
    for (const auto& o : others) options.usedNumbers = std::max(options.usedNumbers, highestPrivateMarkNumber(privateMarksOf(o).marks));
    Composition out = proposed;
    if (fromAi && !options.removed.empty()) {  // a mark that the person has removed doesn't come back with an old draft
        auto own = privateMarksOf(out);
        if (own.state != PrivateState::Unreadable && own.any()) {
            std::erase_if(own.marks, [&](const PrivateMark& m) { return std::find(options.removed.begin(), options.removed.end(), m.id) != options.removed.end(); });
            if (auto s = setPrivateMarks(out, std::move(own.marks)); !s.ok()) return s.error();
        }
    }
    keepPrivateMarks(base, out, options);
    options.rebuilt = false;
    options.missingIsGone = true;
    for (const auto& o : others) keepPrivateMarks(o, out, options);
    const auto before = proposed.metadata.find(kPrivateMarksKey);
    const auto after = std::as_const(out).metadata.find(kPrivateMarksKey);
    const bool same = (before == proposed.metadata.end()) == (after == out.metadata.end()) && (after == out.metadata.end() || before->second == after->second);
    if (same) return R(std::nullopt);
    return R(std::move(out));
}

}  // namespace

UtcTime WorkspaceService::now() const { return clock_ ? clock_() : utcNow(); }

namespace {
Status checkViewPreference(std::string_view scope, std::string_view key, std::optional<std::string_view> value) {
    if (scope.empty() || scope.size() > 64) return Status::fail("ws.service.view_scope", "a view preference scope has 1 to 64 bytes");
    if (key.empty() || key.size() > 128) return Status::fail("ws.service.view_key", "a view preference key has 1 to 128 bytes");
    if (value && value->size() > 4096) return Status::fail("ws.service.view_value", "a view preference value has at most 4096 bytes");
    return okStatus();
}
}  // namespace

Result<std::optional<std::string>> WorkspaceService::viewPreference(std::string_view scope, std::string_view key) {
    if (auto st = checkViewPreference(scope, key, std::nullopt); !st.ok()) return st.error();
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->viewPreference(scope, key);
}

Status WorkspaceService::setViewPreference(std::string_view scope, std::string_view key, std::string_view value) {
    if (auto st = checkViewPreference(scope, key, value); !st.ok()) return st;
    if (store_->readOnly()) return Status::fail("ws.service.read_only", "workspace is open read-only");
    auto tx = store_->write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return Status::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    auto& w = *tx.value();
    // Only the view row: no revision, no event, no decision (the music history never records view changes).
    if (auto st = w.putViewPreference(scope, key, value, now()); !st.ok()) return st;
    return w.commit();
}

Result<WorkspaceService> WorkspaceService::create(WorkspaceStore& store, std::string title, IdGenerator& ids, Clock clock) {
    if (store.readOnly()) return fail<WorkspaceService>("ws.service.read_only", "workspace storage is read-only");
    auto identity = newProjectIdentity(ids, std::move(title));
    if (!identity.ok()) return identity.error();
    const UtcTime t = clock ? clock() : utcNow();
    WorkspaceRecord info{identity->id, identity->title, t, kSchemaVersion, MIDIGENESIS_VERSION};
    auto initial = envelopeFromScore(Composition{});
    if (!initial.ok()) return initial.error();
    auto enc = encodeEnvelope(initial.value());
    if (!enc.ok()) return enc.error();
    auto branchId = ids.next<IdKind::Branch>();
    auto revId = ids.next<IdKind::Revision>();
    auto evtId = ids.next<IdKind::Event>();
    if (!branchId.ok()) return branchId.error();
    if (!revId.ok()) return revId.error();
    if (!evtId.ok()) return evtId.error();

    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto existing = w.workspace();
    if (!existing.ok()) return existing.error();
    if (existing.value()) return fail<WorkspaceService>("ws.service.exists", "storage already holds workspace " + existing.value()->id.str());
    if (auto s = w.insertWorkspace(info); !s.ok()) return s.error();
    for (const auto& b : enc->all())
        if (auto p = w.writeBlobs().put(b.kind, b.bytes); !p.ok()) return p.error();
    BranchRecord main{branchId.value(), "main", BranchKind::Main, std::nullopt, std::nullopt, false, t};
    if (auto s = w.insertBranch(main); !s.ok()) return s.error();
    RevisionRecord root;
    root.id = revId.value();
    root.sequence = 1;
    root.branch = main.id;
    root.envelopeHash = enc->envelope.hash;
    root.scoreHash = enc->score.hash;
    root.planState = PlanState::None;
    root.constraintHash = enc->constraints.hash;
    root.lockHash = enc->locks.hash;
    root.author = Actor::system().label();
    root.reason = "workspace created";
    stampBuildProvenance(root);  // engine version (item 8) and build provenance (MG-645) of this build
    root.createdAt = t;
    if (auto s = w.insertRevision(root); !s.ok()) return s.error();
    if (auto s = w.setBranchHead(main.id, root.id); !s.ok()) return s.error();
    EventRecord ev{evtId.value(), "workspace.created", info.id.str(),
                   eventPayload(Actor::system(), {{"revision", Json(root.id.str())}, {"branch", Json(main.id.str())},
                                           {"build", recordedBuildJson(thisToolchain(), root.id.str())}}), t};  // MG-2609
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return WorkspaceService(store, ids, std::move(clock), std::move(info));
}

Result<WorkspaceService> WorkspaceService::open(WorkspaceStore& store, IdGenerator& ids, Clock clock) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto w = rd.value()->workspace();
    if (!w.ok()) return w.error();
    if (!w.value()) return fail<WorkspaceService>("ws.service.no_workspace", "storage holds no workspace");
    if (w.value()->schemaVersion > kSchemaVersion)
        return fail<WorkspaceService>("ws.schema.newer", "workspace was written by a newer MidiGenesis (schema " +
                                                             std::to_string(w.value()->schemaVersion) + ")");
    return WorkspaceService(store, ids, std::move(clock), *w.value());
}

Result<std::vector<BranchRecord>> WorkspaceService::branches() {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->branches();
}

Result<Snapshot> WorkspaceService::snapshot(std::string_view branch) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto b = findBranch(*rd.value(), branch);
    if (!b.ok()) return b.error();
    auto head = headOf(*rd.value(), b.value());
    if (!head.ok()) return head.error();
    auto env = loadEnvelope(*rd.value(), head.value());
    if (!env.ok()) return env.error();
    return Snapshot{info_.id, b.value(), head.value(), tokenOf(head.value()), std::move(env).take()};
}

Result<Snapshot> WorkspaceService::snapshotAt(std::string_view revision) {
    auto id = parseRevision(revision);
    if (!id.ok()) return id.error();
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto r = findRevision(*rd.value(), id.value());
    if (!r.ok()) return r.error();
    auto all = rd.value()->branches();
    if (!all.ok()) return all.error();
    BranchRecord owner;
    for (const auto& b : all.value())
        if (b.id == r->branch) owner = b;
    auto env = loadEnvelope(*rd.value(), r.value());
    if (!env.ok()) return env.error();
    return Snapshot{info_.id, owner, r.value(), tokenOf(r.value()), std::move(env).take()};
}

Result<RevisionEnvelope> WorkspaceService::envelopeAt(StoreReader& reader, const RevisionRecord& revision) { return loadEnvelope(reader, revision); }

Result<WorkspaceService::Prepared> WorkspaceService::prepare(StoreReader& rd, const ChangeRequest& req, const Actor& caller, StepKind stepKind, bool newBranch) {
    using R = Result<Prepared>;
    if (auto s = checkActor(caller); !s.ok()) return s.error();
    if (req.reason.size() > kMaxReasonBytes || req.scope.size() > kMaxScopeBytes)
        return R::fail("ws.service.text", "reason and scope are limited to 2000 bytes");
    const bool agent = caller.kind == ActorKind::Agent;
    if (agent != (req.kind == ChangeKind::AgentPatch))
        return R::fail("ws.service.not_permitted", agent ? "an agent may only submit agent_patch changes"
                                                         : "agent_patch changes come only from agents");
    if (req.kind == ChangeKind::Approval && caller.kind != ActorKind::User)
        return R::fail("ws.service.not_permitted", "only the person can approve");
    // MG-338: a decision recorded with the version it produced.
    if (req.decision) {
        const DecisionInput& d = *req.decision;
        if (d.kind == DecisionKind::Reject)
            return R::fail("ws.service.decision", "a rejection creates no version and is not recorded on the commit path");
        if (d.rationale.size() > kMaxReasonBytes) return R::fail("ws.service.decision", "decision rationale is limited to 2000 bytes");
        if (d.proposal && (d.kind != DecisionKind::Approve || (req.kind != ChangeKind::Approval && req.kind != ChangeKind::Merge)))
            return R::fail("ws.service.decision", "only an approve decision of an approval or merge may name a proposal");
        if ((d.kind == DecisionKind::Approve || d.kind == DecisionKind::Promote || d.kind == DecisionKind::Lock) && caller.kind != ActorKind::User)
            return R::fail("ws.service.not_permitted", "only the person can approve, promote or lock");
    }
    if (req.kind == ChangeKind::Merge) {
        if (req.mergeParents.empty() || req.mergeParents.size() > kMaxMergeParents)
            return R::fail("ws.service.merge", "a merge names 1..7 additional parents");
        std::set<RevisionId> seen(req.mergeParents.begin(), req.mergeParents.end());
        if (seen.size() != req.mergeParents.size()) return R::fail("ws.service.merge", "merge parents must be distinct");
    } else if (!req.mergeParents.empty()) {
        return R::fail("ws.service.merge", "additional parents are only allowed for kind merge");
    }
    if (req.provider) {
        // MG-2547: a merge that promotes a candidate keeps the candidate's label; every other merge still refuses one.
        const bool promotion = req.kind == ChangeKind::Merge && req.decision && req.decision->kind == DecisionKind::Promote;
        if (req.kind != ChangeKind::AgentPatch && req.kind != ChangeKind::Approval && !promotion)
            return R::fail("ws.service.provider", "provider details are recorded only for agent proposals and approvals");
        if (auto s = validateProviderRef(*req.provider); !s.ok()) return s.error();
    }
    if (req.planOrigin) {  // MG-1236
        if (req.kind != ChangeKind::MglCompile)
            return R::fail("ws.service.plan_origin", "a plan origin is recorded only for kind mgl_compile");
        if (auto st = validatePlanOrigin(*req.planOrigin); !st.ok()) return st.error();
    }
    if (req.recall) {  // MG-3053
        if (req.kind != ChangeKind::MglCompile)
            return R::fail("ws.service.recall", "a compiled input and its source are recorded only for kind mgl_compile");
        if (auto st = validateCompileRecall(*req.recall); !st.ok()) return st.error();
    }
    if (req.draftSource && req.kind != ChangeKind::Approval)  // MG-2887
        return R::fail("ws.service.draft_source", "a draft source is recorded only for approvals");
    if (req.ownRun && (req.kind != ChangeKind::AgentPatch || req.ownRun->empty() || req.ownRun->size() > 64))  // MG-4447
        return R::fail("ws.service.own_run", "a run is named only by its writer's agent_patch (1..64 bytes)");
    if (req.restoreTarget && !isRestoreKind(req.kind))
        return R::fail("ws.service.restore", "a restored target is only recorded for restore, undo and redo");
    auto encoded = encodeEnvelope(req.proposed);  // validates the envelope invariants
    if (!encoded.ok()) return encoded.error();

    auto branch = findBranch(rd, req.branch);
    if (!branch.ok()) return branch.error();
    if (agent && branch->kind == BranchKind::Main)
        return R::fail("ws.service.not_permitted", "an agent may not change the main branch; propose on a draft branch");
    auto head = headOf(rd, branch.value());
    if (!head.ok()) return head.error();
    const std::string current = tokenOf(head.value()).str();
    if (req.baseToken != current)
        return R::fail("ws.service.stale", "change was prepared against " + req.baseToken + " but branch '" + branch->name +
                                               "' is at " + current + "; prepare it again");
    auto base = loadEnvelope(rd, head.value());
    if (!base.ok()) return base.error();
    if (req.decision && req.decision->proposal) {
        auto prop = rd.proposal(*req.decision->proposal);
        if (!prop.ok()) return prop.error();
        if (!prop.value()) return R::fail("ws.service.proposal", "no proposal " + req.decision->proposal->str());
        if (prop.value()->status != ProposalStatus::Pending)
            return R::fail("ws.service.proposal", "proposal " + prop.value()->id.str() + " is " +
                                                      std::string(proposalStatusName(prop.value()->status)) + ", not pending");
    }

    // Locks: only a person's explicit lock change (or undo/redo/restore of one) may change the lock summary; locked
    // material that stays locked must be unchanged.
    // The rule itself is shared with classic songs (lock_rule.h, MG-3931).
    // MG-1641: a stored copy names no lock here, so that the rule below finds none.
    const LockDelta locks = stepKind == StepKind::StoredCopy ? LockDelta{} : lockDelta(base->score, req.proposed.score);
    const LockStep step = isRestoreKind(req.kind)                ? LockStep::GoingBack
                          : req.kind == ChangeKind::LockChange ? LockStep::LockChange
                          : req.kind == ChangeKind::MglCompile ? LockStep::PlanCompile
                                                               : LockStep::Edit;
    bool lockOverrideUsed = false;
    if (locks.changed()) {
        if (caller.kind != ActorKind::User)
            return R::fail("ws.service.not_permitted", "only the person can lock or unlock material");
        // RP-179 C07-R3: a non-interactive command line clears a lock only with the explicit override flag; its use is
        // recorded as the version's author (MG-1226: lockOverrideAuthor of the caller's real driver).
        std::vector<std::string> cleared;
        for (const auto& k : locks.before)
            if (!locks.after.count(k) && k.rfind("trackid:", 0) != 0 && k.rfind("trackname:", 0) != 0 && k.rfind("sectionat:", 0) != 0) cleared.push_back(k);
        if (cleared.empty())
            for (const auto& k : locks.before)
                if (!locks.after.count(k)) cleared.push_back(k);
        const bool locksMayChange = step == LockStep::LockChange || step == LockStep::GoingBack;  // else refused below
        if (caller.nonInteractive && !cleared.empty() && locksMayChange) {
            if (!caller.lockOverride) {
                std::string list;
                for (const auto& k : cleared) {
                    std::string shown = k;
                    for (const auto& s : base->score.sections)  // MG-3561: one of two sections of one name, by its place
                        if (orch::sectionLockKey(s) == k) shown = "section:" + sectionPlace(s);
                    list += (list.empty() ? "" : ", ") + shown;
                }
                return R::fail("ws.service.lock_override_required",
                               "this change clears lock(s) " + list +
                                   "; a non-interactive command clears a lock only with --allow-lock-override; nothing was stored");
            }
            lockOverrideUsed = true;
        }
    }
    // MG-3938: mute, solo and group of a locked track are the person's to change, when the studio says it is their own step.
    const bool ownStep = caller.kind == ActorKind::User && !caller.nonInteractive &&
                         (req.kind == ChangeKind::ManualEdit || req.kind == ChangeKind::LockChange || isRestoreKind(req.kind));
    const ListeningAids aids = ownStep ? req.listeningAids : ListeningAids::Strict;
    // MG-4688: only a command line going back with the override keeps the MG-1226 exemption for formerly locked material.
    const LockStep checked = step == LockStep::GoingBack && lockOverrideUsed ? LockStep::GoingBackOverride : step;
    if (auto st = checkLockRule(base->score, req.proposed.score, locks, checked, aids); !st.ok()) {
        // MG-4688 (research recheck): "unlock it first" helps a restore only. An unlock is a new step, so Undo would only take
        // the unlock back and Redo would lose its list; for those the way on is Restore version (owner wording, draft).
        Error e = st.error();
        static const std::string generic = "; unlock it first, then go back; nothing was stored";
        if (checked == LockStep::GoingBack && e.code == "ws.service.locked")
            if (const auto at = e.message.rfind(generic); at != std::string::npos && at + generic.size() == e.message.size()) {
                const char* tail = req.kind == ChangeKind::Undo   ? "; this step cannot be undone while it is locked; to go further back, unlock it and "
                                                                    "restore the version you want (Edit > Restore version...); nothing was stored"
                                   : req.kind == ChangeKind::Redo ? "; this step cannot be redone while it is locked; unlock it and restore the "
                                                                    "version you want (Edit > Restore version...); nothing was stored"
                                                                  : "; unlock it first, then restore again; nothing was stored";
                e.message = e.message.substr(0, at) + tail;
            }
        return e;
    }
    // MG-655 (R6-029): declared commit scope, checked with the shared scope check (also used by the selective merge).
    if (req.declaredScope) {
        if (auto st = validateDeclaredScope(*req.declaredScope, base->score, req.proposed.score); !st.ok()) return st.error();
        if (auto out = outOfScopeNoteIds(base->score, req.proposed.score, *req.declaredScope); !out.empty())
            return R::fail("ws.service.out_of_scope", "change alters " + std::to_string(out.size()) +
                                                          " note(s) outside its declared scope: " + describeNoteIds(out));
    }
    // MG-3573 (owner 2026-12-13 23:30): notes an AI wrote in an MG Chart are never overwritten by an engine, an agent or a
    // script unless the person accepts the change (ws.service.ai_notes_protected). Songs without chart metadata pass.
    // MG-4447: on the person's run's own draft line, while it holds only the copy it was made from, the run writer's song
    // is the proposal the rule asks for (the main line changes only at the person's Apply).
    bool ownRunsFirstSong = false;
    if (req.ownRun && branch->kind == BranchKind::Draft && branch->forkedFrom && head->id == *branch->forkedFrom) {
        const auto& before = runMarkBefore;
        auto marked = before && before->first == branch->id.str() ? Result<std::string>(before->second) : runMarkOf(rd, branch.value());
        if (!marked.ok()) return marked.error();
        ownRunsFirstSong = marked.value() == *req.ownRun;
    }
    if (auto st = chartproj::checkAiChartNotes(base->score, req.proposed.score, req.kind, caller, ownRunsFirstSong, req.personAccepts); !st.ok()) return st.error();
    std::vector<RevisionRecord> parents;
    for (const auto& p : req.mergeParents) {
        if (p == head->id) return R::fail("ws.service.merge", "the branch head is already the first parent");
        auto r = rd.revision(p);
        if (!r.ok()) return r.error();
        if (!r.value()) return R::fail("ws.service.merge", "merge parent " + p.str() + " does not exist");
        // MG-2011: a promotion is refused when its candidate was rejected; read in this same save, so a rejection stored
        // first always wins over a promotion staged before it.
        if (req.decision && req.decision->kind == DecisionKind::Promote)
            if (auto st = refuseRejectedCandidate(rd, p); !st.ok()) return st.error();
        parents.push_back(*r.value());
    }
    if (req.promotedFrom) {  // MG-4704 (FR-008)
        if (!req.decision || req.decision->kind != DecisionKind::Promote)
            return R::fail("ws.service.merge", "promotedFrom needs a promote decision");
        if (auto st = refuseRejectedCandidate(rd, *req.promotedFrom); !st.ok()) return st.error();
    }
    if (req.restoreTarget) {
        auto t = rd.revision(*req.restoreTarget);
        if (!t.ok()) return t.error();
        if (!t.value()) return R::fail("ws.service.revision", "no revision " + req.restoreTarget->str());
        if (t.value()->envelopeHash != encoded->envelope.hash)
            return R::fail("ws.service.restore", "the proposed content differs from the restored version");
    }
    // MG-4303: no change loses a private mark; only the person's own step on the marks removes one.
    if (stepKind == StepKind::Change) {
        auto kept = keepMarks(rd, info_.id, req, caller, base->score, parents);
        if (!kept.ok()) return kept.error();
        if (newBranch) {  // its start may be older than a mark
            auto all = withMarksThatFollow(rd, info_.id, kept.value() ? *kept.value() : req.proposed.score, formatUtc(now()));
            if (!all.ok()) return all.error();
            if (all.value()) kept = std::move(all);
        }
        if (kept.value()) {
            RevisionEnvelope withMarks = req.proposed;
            withMarks.score = std::move(*kept.value());
            encoded = encodeEnvelope(withMarks);
            if (!encoded.ok()) return encoded.error();
        }
    }
    // MG-379: durable undo/redo. Undo and redo must restore exactly the current top of their stack.
    const bool undoKind = req.kind == ChangeKind::Undo || req.kind == ChangeKind::Redo;
    auto hist = branchHistory(rd, branch.value(), head.value());
    // A damaged undo record never blocks ordinary changes: they start fresh stacks; undo/redo are refused.
    if (!hist.ok() && (undoKind || hist.error().code != "ws.service.metadata")) return hist.error();
    if (!hist.ok()) hist = UndoHistory{};
    std::string draftHash;
    if (req.draftSource) {  // MG-2887
        auto d = rd.revision(*req.draftSource);
        if (!d.ok()) return d.error();
        if (!d.value()) return R::fail("ws.service.draft_source", "no draft version " + req.draftSource->str());
        // MG-2900: approving a stored draft is a door into the song too; a draft that is rejected now is refused as at promotion.
        if (auto st = refuseRejectedCandidate(rd, *req.draftSource); !st.ok()) return st.error();
        draftHash = d.value()->envelopeHash;
    }
    Prepared out{branch.value(), head.value(), std::move(encoded).take(), false};
    out.lockOverride = lockOverrideUsed;
    out.draftHash = std::move(draftHash);
    out.noop = out.encoded.envelope.hash == out.head.envelopeHash;
    if (undoKind) {
        const bool undo = req.kind == ChangeKind::Undo;
        const auto& top = undo ? hist->undo : hist->redo;
        if (!top) return R::fail("ws.service.undo", undo ? "nothing to undo on this branch" : "nothing to redo on this branch");
        auto node = undoNodeOf(rd, *top);
        if (!node.ok()) return node.error();
        if (!req.restoreTarget || *req.restoreTarget != node->value)
            return R::fail("ws.service.undo", std::string(undo ? "undo" : "redo") + " restores " + node->value.str() + " only");
        const auto& other = undo ? hist->redo : hist->undo;
        auto d = depthOf(rd, other);
        if (!d.ok()) return d.error();
        out.push = UndoNode{head->id, other, d.value() + 1};
        if (undo) {
            out.undoTop = node->next;
            out.redoSelf = true;
        } else {
            out.redoTop = node->next;
            out.undoSelf = true;
        }
    } else {
        auto d = depthOf(rd, hist->undo);
        if (!d.ok() && d.error().code != "ws.service.metadata") return d.error();
        if (d.ok()) out.push = UndoNode{head->id, hist->undo, d.value() + 1};
        else out.push = UndoNode{head->id, std::nullopt, 1};  // damaged stack below: start fresh
        out.undoSelf = true;
    }
    return out;
}

Result<StagedChange> WorkspaceService::stage(const ChangeRequest& request, const Actor& caller) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto p = prepare(*rd.value(), request, caller);
    if (!p.ok()) return p.error();
    return StagedChange{p->branch, p->head.id, tokenOf(p->head), p->encoded.envelope.hash, p->noop, request.kind};
}

Result<CommitResult> WorkspaceService::commitStoredCopy(const ChangeRequest& request, const Actor& caller) {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto c = writeCommit(*tx.value(), request, caller, StepKind::StoredCopy);
    if (!c.ok()) return c.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return c;
}

// ---------------- MG-1835 what this service stored ----------------

void WorkspaceService::noteStored(const CommitResult& stored) {
    if (!stored.branch) return;
    std::lock_guard<std::mutex> g(storedHere_->m);
    storedHere_->byBranch.insert_or_assign(stored.branch->str(), StoredHere{stored.revision, stored.storedAt});
}

std::optional<WorkspaceService::StoredHere> WorkspaceService::lastStoredHere(const BranchId& branch) const {
    std::lock_guard<std::mutex> g(storedHere_->m);
    const auto it = storedHere_->byBranch.find(branch.str());
    if (it == storedHere_->byBranch.end()) return std::nullopt;
    return it->second;
}

bool WorkspaceService::storedAnythingHere() const {
    std::lock_guard<std::mutex> g(storedHere_->m);
    return !storedHere_->byBranch.empty();
}

void WorkspaceService::forgetStoredHere() {
    std::lock_guard<std::mutex> g(storedHere_->m);
    storedHere_->byBranch.clear();
}

Result<CommitResult> WorkspaceService::commit(const ChangeRequest& request, const Actor& caller) {
    using R = Result<CommitResult>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    const RunMarkRead runMark(*store_, request);
    return writeWithDamagedEvents(*store_, info_.id, false, [&]() -> R {
        auto tx = store_->write();
        if (!tx.ok()) {
            if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
            return tx.error();
        }
        auto& w = *tx.value();
        auto c = writeCommit(w, request, caller);
        if (!c.ok()) return c.error();
        if (auto s = w.commit(); !s.ok()) return s.error();
        noteStored(c.value());
        return c;
    });
}

// MG-342 amendment (owner decision 2026-12-01, "Separate undo steps"): ordered versions in one transaction.
Result<std::vector<CommitResult>> WorkspaceService::commitSequence(std::vector<ChangeRequest> requests, const Actor& caller) {
    using R = Result<std::vector<CommitResult>>;
    if (requests.empty()) return R::fail("ws.service.sequence", "no change to store");
    for (const auto& r : requests)
        if (r.branch != requests.front().branch) return R::fail("ws.service.sequence", "a change sequence names one branch");
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    auto tx = store_->write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    auto& w = *tx.value();
    auto out = writeSequence(w, requests, caller);
    if (!out.ok()) return out.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    noteStored(out->back());
    return out;
}

Result<std::vector<CommitResult>> WorkspaceService::writeSequence(StoreTransaction& w, std::vector<ChangeRequest>& requests, const Actor& caller, bool newBranch) {
    using R = Result<std::vector<CommitResult>>;
    std::vector<CommitResult> out;
    out.reserve(requests.size());
    std::string base = requests.front().baseToken;
    for (auto& req : requests) {
        req.baseToken = base;
        auto c = writeCommit(w, req, caller, StepKind::Change, newBranch && out.empty());
        if (!c.ok()) {
            if (c.error().code == "ws.service.noop") continue;  // equal to the version before it: no version of its own
            return c.error();                                    // nothing visible: the transaction rolls back
        }
        base = c->token.str();
        out.push_back(std::move(c).take());
    }
    if (out.empty()) return R::fail("ws.service.noop", "the change does not alter the version");
    return out;
}

Result<CommitResult> WorkspaceService::writeCommit(StoreTransaction& w, const ChangeRequest& request, const Actor& caller, StepKind step, bool newBranch) {
    using R = Result<CommitResult>;
    auto revId = ids_->next<IdKind::Revision>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!revId.ok()) return revId.error();
    if (!evtId.ok()) return evtId.error();
    std::optional<DecisionId> decId;
    if (request.decision) {
        auto d = ids_->next<IdKind::Decision>();
        if (!d.ok()) return d.error();
        decId = d.value();
    }
    // Compare-and-commit: the head is re-read inside the single write transaction.
    auto p = prepare(w, request, caller, step, newBranch);
    if (!p.ok()) return p.error();
    if (p->noop && !isRestoreKind(request.kind) && request.kind != ChangeKind::Merge)
        return R::fail("ws.service.noop", "the change does not alter the version");
    for (const auto& b : p->encoded.all())
        if (auto put = w.writeBlobs().put(b.kind, b.bytes); !put.ok()) return put.error();
    auto seq = w.maxSequence();
    if (!seq.ok()) return seq.error();
    const UtcTime t = now();
    RevisionRecord r;
    r.id = revId.value();
    r.sequence = seq.value() + 1;
    r.branch = p->branch.id;
    r.envelopeHash = p->encoded.envelope.hash;
    r.scoreHash = p->encoded.score.hash;
    r.planState = request.proposed.planState;
    if (p->encoded.plan) r.planHash = p->encoded.plan->hash;
    r.constraintHash = p->encoded.constraints.hash;
    r.lockHash = p->encoded.locks.hash;
    const std::string author = p->lockOverride ? std::string(lockOverrideAuthor(caller.driver)) : caller.label();  // MG-1226
    r.author = author;
    r.reason = request.reason;
    r.scope = request.scope;
    r.createdAt = t;
    stampBuildProvenance(r);  // research mismatch item 8 and MG-645: the engine and build that produced this revision
    r.parents.push_back(p->head.id);
    for (const auto& m : request.mergeParents) r.parents.push_back(m);
    if (auto s = w.insertRevision(r); !s.ok()) return s.error();
    if (auto s = w.setBranchHead(p->branch.id, r.id); !s.ok()) return s.error();
    // MG-338: the decision and the proposal approval belong to the same transaction as the version.
    if (request.decision) {
        const DecisionInput& d = *request.decision;
        DecisionRecord rec{*decId, d.kind, d.proposal, p->head.id, r.id, caller.label(), d.rationale, t};
        if (auto s = w.insertDecision(rec); !s.ok()) return s.error();
        if (d.proposal)
            if (auto s = w.setProposalStatus(*d.proposal, ProposalStatus::Pending, ProposalStatus::Approved, t); !s.ok()) return s.error();
    }
    // MG-379 undo/redo stacks after this version.
    Json historyJson = Json::object();
    historyJson["undo"] = p->undoSelf ? Json(r.id.str()) : refJson(p->undoTop);
    historyJson["redo"] = p->redoSelf ? Json(r.id.str()) : refJson(p->redoTop);
    Json pushJson = Json::object();
    pushJson["value"] = Json(p->push.value.str());
    pushJson["next"] = refJson(p->push.next);
    pushJson["depth"] = Json(p->push.depth);
    historyJson["push"] = pushJson;
    // MG-378 metadata, recorded with the version in the same transaction.
    Json merged = Json::array();
    for (const auto& m : request.mergeParents) merged.push(Json(m.str()));
    Json provider;
    if (request.provider) {
        provider = Json::object();
        provider["profile"] = Json(request.provider->profile);
        provider["model"] = Json(request.provider->model);
    }
    std::string payload = eventPayload(author, {{"branch", Json(p->branch.id.str())},
                                                {"kind", Json(std::string(changeKindName(request.kind)))},
                                                {"revision", Json(r.id.str())},
                                                {"sequence", Json(r.sequence)},
                                                {"meta", Json(1)},
                                                {"author_type", Json(std::string(actorKindName(caller.kind)))},
                                                {"role", Json(caller.kind == ActorKind::Agent ? caller.role : std::string())},
                                                {"base_revision", Json(p->head.id.str())},
                                                {"base_hash", Json(p->head.envelopeHash)},
                                                {"result_hash", Json(r.envelopeHash)},
                                                {"merge_parents", merged},
                                                {"target", request.restoreTarget ? Json(request.restoreTarget->str()) : Json()},
                                                {"provider", provider},
                                                {"history", historyJson},
                                                {"build", recordedBuildJson(thisToolchain(), r.id.str())}});  // MG-2609
    if (decId) {  // only commits that carry a decision name it (existing payloads unchanged)
        Json j = Json::parse(payload).value();
        j["decision"] = decId->str();
        payload = j.dump();
    }
    if (request.planOrigin) {  // MG-1236: only compiles that name their plan's origin carry it (existing payloads unchanged)
        Json j = Json::parse(payload).value();
        Json o = Json::object();
        o["model"] = request.planOrigin->model;
        o["audit_id"] = Json(request.planOrigin->auditId);
        j["plan_origin"] = o;
        payload = j.dump();
    }
    if (request.draftSource) {  // MG-2887: only approvals that name their draft carry it (existing payloads unchanged)
        Json j = Json::parse(payload).value();
        Json o = Json::object();
        o["revision"] = Json(request.draftSource->str());
        o["hash"] = Json(p->draftHash);
        j["draft_source"] = o;
        payload = j.dump();
    }
    if (request.recall) {  // MG-3053: only compiles that name their source carry it (existing payloads unchanged)
        Json j = Json::parse(payload).value();
        // The input can be far larger than an event payload, so it is a draft blob of the same transaction; the payload
        // names its content hash, which every verified read checks.
        auto put = w.writeBlobs().put(BlobKind::Draft, request.recall->input);
        if (!put.ok()) return put.error();
        Json o = Json::object();
        o["input"] = put->ref.hash;
        o["source"] = request.recall->source;
        o["event_digest"] = canonicalEventDigest(request.proposed.score);
        j["recall"] = o;
        payload = j.dump();
    }
    EventRecord ev{evtId.value(), "revision.committed", r.id.str(), std::move(payload), t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    // MG-561: writes that belong to the same change (e.g. the approval's task move and decision record), inside the
    // caller's write transaction; the caller (commit / commitSequence) commits it.
    if (request.alsoInTransaction)
        if (auto s = request.alsoInTransaction(w, r.id); !s.ok()) return s.error();
    return CommitResult{r.id, r.sequence, tokenOf(r), ev.id, decId, r.branch, r.createdAt};
}

Result<CommitResult> WorkspaceService::restore(std::string_view branch, std::string_view baseToken, std::string_view target, ChangeKind kind,
                                               std::string reason, const Actor& caller, ListeningAids aids) {
    using R = Result<CommitResult>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (!isRestoreKind(kind)) return R::fail("ws.service.kind", "restore needs kind restore, undo or redo");
    auto t = snapshotAt(target);
    if (!t.ok()) return t.error();
    ChangeRequest req;
    req.branch = std::string(branch);
    req.baseToken = std::string(baseToken);
    req.proposed = t->envelope;
    req.kind = kind;
    req.reason = std::move(reason);
    req.scope = "restore " + t->revision.id.str();
    req.restoreTarget = t->revision.id;
    req.listeningAids = aids;
    return commit(req, caller);
}

Result<BranchRecord> WorkspaceService::createBranch(std::string name, BranchKind kind, std::string_view from, const Actor& caller) {
    return branchAt(std::move(name), kind, from, std::nullopt, caller);
}

Result<BranchRecord> WorkspaceService::createBranchFromVersion(std::string name, BranchKind kind, std::string_view versionName,
                                                               const Actor& caller) {
    auto v = findVersionName(versionName);
    if (!v.ok()) return v.error();
    return branchAt(std::move(name), kind, v->revision.str(), v.value(), caller);
}

Result<BranchRecord> WorkspaceService::createRunBranch(std::string name, std::string_view from, std::string runId, const Actor& caller) {
    if (auto s = checkRunMark(caller, runId); !s.ok()) return s.error();
    return branchAt(std::move(name), BranchKind::Draft, from, std::nullopt, caller, runId);
}

// MG-381: one branch record and one event in one transaction; nothing existing changes. The source version's content is
// verified (decoded through the verified blob store) before the branch is created, and the new branch shares it.
Result<BranchRecord> WorkspaceService::branchAt(std::string name, BranchKind kind, std::string_view from,
                                                const std::optional<NamedVersion>& version, const Actor& caller, const std::string& runId) {
    using R = Result<BranchRecord>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    // An assistant makes no branch of a closed song whose events are damaged.
    return writeWithDamagedEvents(*store_, info_.id, caller.kind == ActorKind::Agent, [&]() -> R {
        auto tx = store_->write();
        if (!tx.ok()) {
            if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
            return tx.error();
        }
        auto& w = *tx.value();
        auto rec = writeBranch(w, name, kind, from, version, caller, runId);
        if (!rec.ok()) return rec.error();
        if (auto s = writeMarksThatFollow(w, rec.value(), caller); !s.ok()) return s.error();
        if (auto s = w.commit(); !s.ok()) return s.error();
        return rec;
    });
}

Status WorkspaceService::writeMarksThatFollow(StoreTransaction& w, BranchRecord& branch, const Actor& caller) {
    auto head = headOf(w, branch);
    if (!head.ok()) return head.error();
    auto env = loadEnvelope(w, head.value());
    if (!env.ok()) return env.error();
    auto marked = withMarksThatFollow(w, info_.id, env->score, formatUtc(now()));
    if (!marked.ok()) return marked.error();
    if (!marked.value()) return okStatus();
    ChangeRequest req;
    req.branch = branch.id.str();
    req.baseToken = tokenOf(head.value()).str();
    req.proposed = std::move(env).take();
    req.proposed.score = std::move(*marked.value());
    req.kind = caller.kind == ActorKind::Agent ? ChangeKind::AgentPatch : ChangeKind::LockChange;
    req.reason = "kept the private marks";
    auto c = writeCommit(w, req, caller, StepKind::PrivateMarks);
    if (!c.ok()) return c.error();
    branch.head = c->revision;
    return okStatus();
}

// MG-4109: a new draft branch and its first version in one transaction, so a refused or failed version leaves no branch and
// no branch.created event behind, and no reader sees the branch without the version.
Result<CommitResult> WorkspaceService::commitOnNewBranch(std::string name, BranchKind kind, std::string_view from, ChangeRequest request,
                                                         const Actor& caller, const std::optional<PersonsStep>& step) {
    using R = Result<CommitResult>;
    if (step) {  // MG-4378: the line is the person's, its first version the agent's
        if (kind != BranchKind::Draft) return R::fail("ws.service.kind", "a proposal has a draft line");
        if (auto s = checkRunMark(step->person, step->id); !s.ok()) return s.error();
        request.ownRun = step->id;
    }
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    return writeWithDamagedEvents(*store_, info_.id, caller.kind == ActorKind::Agent, [&]() -> R {
        auto tx = store_->write();
        if (!tx.ok()) {
            if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
            return tx.error();
        }
        auto& w = *tx.value();
        auto rec = writeBranch(w, name, kind, from, std::nullopt, step ? step->person : caller, step ? step->id : std::string());
        if (!rec.ok()) return rec.error();
        request.branch = rec->name;
        auto c = writeCommit(w, request, caller, StepKind::Change, true);
        if (!c.ok()) return c.error();  // the transaction is rolled back: neither the branch nor the version is stored
        if (auto s = w.commit(); !s.ok()) return s.error();
        noteStored(c.value());
        return c;
    });
}

// MG-4256: as commitOnNewBranch, for a change that is stored as several versions.
Result<std::vector<CommitResult>> WorkspaceService::commitSequenceOnNewBranch(std::string name, BranchKind kind, std::string_view from,
                                                                              std::vector<ChangeRequest> requests, const Actor& creator,
                                                                              const Actor& caller) {
    using R = Result<std::vector<CommitResult>>;
    if (requests.empty()) return R::fail("ws.service.sequence", "no change to store");
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    return writeWithDamagedEvents(*store_, info_.id, caller.kind == ActorKind::Agent, [&]() -> R {
        auto tx = store_->write();
        if (!tx.ok()) {
            if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
            return tx.error();
        }
        auto& w = *tx.value();
        auto rec = writeBranch(w, name, kind, from, std::nullopt, creator);
        if (!rec.ok()) return rec.error();
        for (auto& r : requests) r.branch = rec->name;
        auto out = writeSequence(w, requests, caller, true);
        if (!out.ok()) return out.error();  // the transaction is rolled back: neither the branch nor a version is stored
        if (auto s = w.commit(); !s.ok()) return s.error();
        noteStored(out->back());
        return out;
    });
}

// The checks and writes of one new branch inside an open write transaction (no store commit).
Result<BranchRecord> WorkspaceService::writeBranch(StoreTransaction& w, std::string name, BranchKind kind, std::string_view from,
                                                   const std::optional<NamedVersion>& version, const Actor& caller, const std::string& runId) {
    using R = Result<BranchRecord>;
    if (auto s = checkActor(caller); !s.ok()) return s.error();
    if (kind == BranchKind::Main) return R::fail("ws.service.kind", "a workspace has exactly one main branch");
    if (name.empty() || name.size() > kMaxBranchNameBytes || hasControl(name))
        return R::fail("ws.service.name", "branch names are 1..128 bytes without control characters");
    auto id = ids_->next<IdKind::Branch>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!id.ok()) return id.error();
    if (!evtId.ok()) return evtId.error();
    auto all = w.branches();
    if (!all.ok()) return all.error();
    const std::string key = asciiLower(name);
    for (const auto& b : all.value())
        if (asciiLower(b.name) == key) return R::fail("ws.service.name", "a branch named '" + b.name + "' already exists");
    RevisionRecord start;
    std::optional<BranchRecord> sourceBranch;
    if (from.substr(0, 4) == "rev_") {
        auto rid = parseRevision(from);
        if (!rid.ok()) return rid.error();
        auto r = findRevision(w, rid.value());
        if (!r.ok()) return r.error();
        start = r.value();
    } else {
        auto b = findBranch(w, from);
        if (!b.ok()) return b.error();
        auto h = headOf(w, b.value());
        if (!h.ok()) return h.error();
        start = h.value();
        sourceBranch = b.value();
    }
    if (version && version->envelopeHash != start.envelopeHash)
        return R::fail("ws.version.content", "version '" + version->name + "' no longer has the content it was named with");
    // Never branch from content that cannot be verified.
    if (auto env = loadEnvelope(w, start); !env.ok()) return env.error();
    const UtcTime t = now();
    BranchRecord rec{id.value(), std::move(name), kind, start.id, start.id, false, t};
    if (auto s = w.insertBranch(rec); !s.ok()) return s.error();
    Json source = Json::object();
    if (sourceBranch) {
        source["branch"] = Json(sourceBranch->id.str());
        source["token"] = Json(tokenOf(start).str());
    }
    if (version) source["version_name"] = Json(version->name);
    EventRecord ev{evtId.value(), "branch.created", rec.id.str(),
                   eventPayload(caller, {{"branch", Json(rec.id.str())}, {"from", Json(start.id.str())},
                                         {"kind", Json(std::string(branchKindName(kind)))},
                                         {"envelope_hash", Json(start.envelopeHash)}, {"source", source}}),
                   t};
    if (!runId.empty()) {  // MG-4447: the mark of the person's run, written with the line and never afterwards
        Json p = Json::parse(ev.payload).value();
        p["run"] = Json(runId);
        ev.payload = p.dump();
    }
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    return rec;
}

Result<std::vector<RevisionSummary>> WorkspaceService::history(std::string_view branch, std::size_t limit) {
    using R = Result<std::vector<RevisionSummary>>;
    if (limit < 1 || limit > kMaxHistoryLimit) return R::fail("ws.service.limit", "history limit must be 1..1000");
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto b = findBranch(*rd.value(), branch);
    if (!b.ok()) return b.error();
    std::vector<RevisionSummary> out;
    std::optional<RevisionId> cur = b->head;
    while (cur && out.size() < limit) {
        auto r = findRevision(*rd.value(), *cur);
        if (!r.ok()) return r.error();
        out.push_back({r.value(), tokenOf(r.value())});
        cur = r->parents.empty() ? std::nullopt : std::optional<RevisionId>(r->parents.front());
    }
    return out;
}

Result<std::vector<RevisionSummary>> WorkspaceService::historyFrom(std::string_view branch, std::string_view from, std::size_t limit) {
    using R = Result<std::vector<RevisionSummary>>;
    if (limit < 1 || limit > kMaxHistoryLimit) return R::fail("ws.service.limit", "history limit must be 1..1000");
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto b = findBranch(*rd.value(), branch);
    if (!b.ok()) return b.error();
    std::vector<RevisionSummary> out;
    bool found = false;
    std::optional<RevisionId> cur = b->head;
    while (cur && out.size() < limit) {
        auto r = findRevision(*rd.value(), *cur);
        if (!r.ok()) return r.error();
        if (!found && r->id.str() == from) found = true;
        if (found) out.push_back({r.value(), tokenOf(r.value())});
        cur = r->parents.empty() ? std::nullopt : std::optional<RevisionId>(r->parents.front());
    }
    if (!found) return R::fail("ws.service.revision", "version is not on the branch's line of versions");
    return out;
}

Result<CheckpointRecord> WorkspaceService::checkpoint(std::string_view branch, CheckpointReason reason, std::optional<std::string> draft,
                                                      const Actor& caller, std::optional<SessionId> session) {
    return writeCheckpoint(branch, reason, std::move(draft), false, caller, std::move(session));
}

Result<CheckpointRecord> WorkspaceService::checkpointKeepingDraft(std::string_view branch, CheckpointReason reason, const Actor& caller,
                                                                  std::optional<SessionId> session) {
    return writeCheckpoint(branch, reason, std::nullopt, true, caller, std::move(session));
}

Result<CheckpointRecord> WorkspaceService::writeCheckpoint(std::string_view branch, CheckpointReason reason, std::optional<std::string> draft,
                                                           bool keepDraft, const Actor& caller, std::optional<SessionId> session) {
    using R = Result<CheckpointRecord>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (caller.kind == ActorKind::Agent) return R::fail("ws.service.not_permitted", "agents do not checkpoint the person's drafts");
    auto id = ids_->next<IdKind::Checkpoint>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!id.ok()) return id.error();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto b = findBranch(w, branch);
    if (!b.ok()) return b.error();
    auto h = headOf(w, b.value());
    if (!h.ok()) return h.error();
    CheckpointRecord rec{id.value(), b->id, h->id, std::move(session), std::nullopt, reason, now()};  // MG-2181 origin
    if (draft) {
        auto put = w.writeBlobs().put(BlobKind::Draft, checkpointDraftWithoutKeys(std::move(*draft)));  // MG-5023: whoever writes it
        if (!put.ok()) return put.error();
        rec.draftHash = put->ref.hash;
    } else if (keepDraft) {  // MG-4387: only its name; the text isn't read, so damaged text can't stop the record
        const auto newest = w.draftCheckpoints(b->id, 1);  // an older version left records without a text after it
        if (!newest.ok()) return newest.error();
        if (!newest.value().empty()) rec.draftHash = newest.value().front().draftHash;
        // MG-5023: a kept draft of an earlier version that holds an access key gives way to [secret] here too. A text that can't be
        // read is kept by its name, as before (MG-4387).
        if (rec.draftHash)
            if (auto text = w.blobs().get(*rec.draftHash, BlobKind::Draft); text.ok())
                if (std::string clean = checkpointDraftWithoutKeys(text.value()); clean != text.value()) {
                    auto put = w.writeBlobs().put(BlobKind::Draft, std::move(clean));
                    if (!put.ok()) return put.error();
                    rec.draftHash = put->ref.hash;
                }
    }
    if (auto s = w.insertCheckpoint(rec); !s.ok()) return s.error();
    EventRecord ev{evtId.value(), "checkpoint.created", rec.id.str(),
                   eventPayload(caller, {{"branch", Json(b->id.str())}, {"reason", Json(std::string(checkpointReasonName(reason)))},
                                         {"revision", Json(h->id.str())}}),
                   rec.createdAt};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return rec;
}

Result<std::optional<CheckpointInfo>> WorkspaceService::latestCheckpoint(std::string_view branch) {
    using R = Result<std::optional<CheckpointInfo>>;
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto b = findBranch(*rd.value(), branch);
    if (!b.ok()) return b.error();
    auto c = rd.value()->latestCheckpoint(b->id);
    if (!c.ok()) return c.error();
    if (!c.value()) return R(std::optional<CheckpointInfo>{});
    CheckpointInfo info{*c.value(), std::nullopt};
    if (info.record.draftHash) {
        auto d = rd.value()->blobs().get(*info.record.draftHash, BlobKind::Draft);
        if (!d.ok()) return d.error();
        info.draft = d.value();
    }
    return R(std::optional<CheckpointInfo>(std::move(info)));
}

Result<std::vector<CheckpointRecord>> WorkspaceService::draftCheckpoints(std::string_view branch, std::size_t limit) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto b = findBranch(*rd.value(), branch);
    if (!b.ok()) return b.error();
    return rd.value()->draftCheckpoints(b->id, limit);
}

Result<std::string> WorkspaceService::draftOf(const CheckpointRecord& checkpoint) {
    if (!checkpoint.draftHash) return Result<std::string>::fail("ws.service.no_draft", "the checkpoint holds no draft");
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->blobs().get(*checkpoint.draftHash, BlobKind::Draft);
}

Result<RevisionGraph> WorkspaceService::graph() {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return RevisionGraph::load(*rd.value());
}

namespace {
// MG-4050 T016 (judge): errors that say the store can't be read right now (busy, locked, a read that failed, no
// permission), not that a record is damaged; the check passes them on as "can't be checked now".
bool checkNotNow(const std::string& c) {
    return c == "ws.store.busy" || c == "ws.store.io" || c == "ws.store.locked" || c == "ws.store.permission";
}
}  // namespace

Result<GraphReport> WorkspaceService::verifyGraph(bool content) {
    std::vector<RevisionId> ids;
    Result<GraphReport> report = [&]() -> Result<GraphReport> {
        auto rd = store_->read();
        if (!rd.ok()) return rd.error();
        auto& reader = *rd.value();
        auto rep = verifyRevisionGraph(reader, content);
        if (!rep.ok() || !content) return rep;
        if (auto g = RevisionGraph::load(reader); g.ok())
            for (const auto& r : g->records()) ids.push_back(r.id);
        else if (checkNotNow(g.error().code))  // judge: a busy store is not damage; can't be checked now
            return g.error();
        else  // MG-4050 T016 (research R305): a graph that can't be loaded is never passed as sound
            rep.value().findings.push_back(GraphFinding{"ws.graph.commit_record", info_.id.str(), ""});
        // F6-9: the workspace.created record (no hash covers it either) names an initial version and a branch that exist.
        auto events = reader.eventsFor(info_.id.str());
        if (!events.ok()) {  // MG-4050 T016: an unreadable creation record is reported, not dropped
            const std::string& c = events.error().code;
            if (checkNotNow(c)) return events.error();  // not now
            rep.value().findings.push_back(GraphFinding{"ws.graph.commit_record", info_.id.str(), ""});
        }
        if (events.ok()) {
            int created = 0;
            bool intact = true;
            for (const auto& e : events.value()) {
                if (e.kind != "workspace.created") continue;
                ++created;
                auto j = Json::parse(e.payload);
                const bool named = j.ok() && j->contains("build");  // MG-2609
                if (!j.ok() || !j->isObject() || j->asObject().size() != (named ? 4u : 3u) ||
                    (named && !recordedBuildFromJson(j.value()["build"], j.value()["revision"].asString())) || j.value()["actor"].asString() != Actor::system().label()) {
                    intact = false;
                    continue;
                }
                const Json& o = j.value();
                auto root = optRevision(o["revision"]);
                auto rootRecord = root ? findRevision(reader, *root) : Result<RevisionRecord>::fail("ws.service.metadata", "");
                auto branch = BranchId::parse(o["branch"].asString());
                auto branches = reader.branches();
                const bool branchExists = branch.ok() && branches.ok() &&
                                          std::any_of(branches->begin(), branches->end(),
                                                      [&](const BranchRecord& b) { return b.id == branch.value(); });
                if (!rootRecord.ok() || !rootRecord->parents.empty() || !branchExists) intact = false;
            }
            if (created > 1 || !intact) rep.value().findings.push_back(GraphFinding{"ws.graph.commit_record", info_.id.str(), ""});
        }
        return rep;
    }();
    if (!report.ok() || !content) return report;
    // Chore F6-9 (MG-564 gap): with `content`, every version's commit record (the revision.committed event, which no
    // hash covers) is cross-checked against the version record, as revisionMetadata does for display; a changed byte in
    // a field name, in a field it checks (actor, branch, kind, revision, sequence, base revision and hashes, merge
    // parents, target, provider) or in the undo record is reported instead of passing silently. MG-4050 T016 (research
    // R305): every error is reported, not only ws.service.metadata, so a version whose records can't be read or don't
    // agree never passes as sound (a changed event id: revisionMetadata compares it with the version's id).
    // Judge 2026-12-26: a store that is busy or can't be read right now is not damage; that error is passed on, so the
    // check says it can't be done now instead of naming a version.
    for (const auto& id : ids) {
        auto meta = revisionMetadata(id.str());
        if (meta.ok()) continue;
        if (checkNotNow(meta.error().code)) return meta.error();
        report.value().findings.push_back(GraphFinding{"ws.graph.commit_record", id.str(), ""});
    }
    return report;
}

Result<RevisionMetadata> WorkspaceService::revisionMetadata(std::string_view revision) {
    using R = Result<RevisionMetadata>;
    auto id = parseRevision(revision);
    if (!id.ok()) return R::fail("ws.service.revision", "malformed revision id");
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto& reader = *rd.value();
    auto rec = findRevision(reader, id.value());
    if (!rec.ok()) return rec.error();
    const RevisionRecord& r = rec.value();
    auto mismatch = [&](const std::string& what) { return R::fail("ws.service.metadata", "metadata of " + r.id.str() + ": " + what); };
    RevisionMetadata m;
    m.revision = r.id;
    m.sequence = r.sequence;
    m.branch = r.branch;
    m.author = r.author;
    m.rationale = r.reason;
    m.scope = r.scope;
    m.createdAt = r.createdAt;
    m.resultHash = r.envelopeHash;
    m.build = toolchainOf(r);
    if (r.author == "user" || r.author == kImportAuthor || isLockOverrideAuthor(r.author)) m.authorType = ActorKind::User;  // MG-1226: all three override authors
    else if (r.author == "system") m.authorType = ActorKind::System;
    else if (r.author.rfind("agent:", 0) == 0 && r.author.size() > 6) {
        m.authorType = ActorKind::Agent;
        m.role = r.author.substr(6);
    } else {
        return mismatch("unknown author '" + r.author + "'");
    }
    if (!r.parents.empty()) {
        auto base = findRevision(reader, r.parents.front());
        if (!base.ok()) return base.error();
        m.baseRevision = base->id;
        m.baseHash = base->envelopeHash;
        m.mergeParents.assign(r.parents.begin() + 1, r.parents.end());
    }
    auto events = reader.eventsFor(r.id.str());
    if (!events.ok()) return events.error();
    std::vector<const EventRecord*> commits;
    for (const auto& e : events.value())
        if (e.kind == "revision.committed") commits.push_back(&e);
    if (commits.size() > 1) return mismatch("several commit records");
    if (commits.empty()) {
        if (!r.parents.empty()) return mismatch("no commit record");
        m.operation = "create";  // the initial version is written with workspace.created
        auto created = reader.eventsFor(info_.id.str());
        if (!created.ok()) return created.error();
        for (const auto& e : created.value()) {  // MG-2609
            if (e.kind != "workspace.created") continue;
            auto c = Json::parse(e.payload);
            if (!c.ok() || c.value()["revision"].asString() != r.id.str() || !c->contains("build")) continue;
            auto build = recordedBuildFromJson(c.value()["build"], r.id.str());
            if (!build) return mismatch("damaged build data");
            m.build = std::move(*build);
        }
        return m;
    }
    // MG-4050 T016: nothing else names the record's own id. writeCommit takes both ids one right after the other from one
    // generator whose ids only rise, also when the clock is set back, so the record's id comes after the version's and
    // carries the same time; a minute is far more than the two calls need.
    const Uuid& recordId = commits.front()->id.uuid();
    if (!(r.id.uuid() < recordId) || recordId.unixMillis() - r.id.uuid().unixMillis() > 60000) return mismatch("record id differs");
    auto j = Json::parse(commits.front()->payload);
    if (!j.ok() || !j->isObject()) return mismatch("unreadable commit record");
    const Json& p = j.value();
    m.operation = p["kind"].asString();
    if (!changeKindFromName(m.operation)) return mismatch("unknown operation '" + m.operation + "'");
    if (p["actor"].asString() != r.author) return mismatch("author differs");
    if (p.contains("branch") && p["branch"].asString() != r.branch.str()) return mismatch("branch differs");
    // F6-9: the record holds only the fields its writer has ever written, names its own id and sequence (written by
    // every version of the writer), and its undo record (MG-379) names versions that exist, so a changed byte in a key
    // or in one of these values is reported rather than read past.
    static const std::set<std::string, std::less<>> kCommitKeys{
        "actor",     "branch",        "kind",          "revision", "sequence", "meta",    "author_type", "role",
        "base_revision", "base_hash", "result_hash", "merge_parents", "target", "provider", "history", "decision", "plan_origin", "build",
        "draft_source",   // MG-2887
        "recall"};        // MG-3053
    for (const auto& field : p.asObject())
        if (!kCommitKeys.count(field.first)) return mismatch("unknown field in the commit record");
    for (const char* key : {"actor", "branch", "kind", "revision", "sequence"})
        if (!p.contains(key)) return mismatch(std::string("commit record without '") + key + "'");
    if (p["revision"].asString() != r.id.str()) return mismatch("revision differs");
    if (!p["sequence"].isNumber() || p["sequence"].asInt() != static_cast<std::int64_t>(r.sequence)) return mismatch("sequence differs");
    if (p.contains("build")) {  // MG-2609
        auto build = recordedBuildFromJson(p["build"], r.id.str());
        if (!build) return mismatch("damaged build data");
        // A value the version record does not hold ("unknown": a song stored in a format from before the record kept it, and
        // migrated) makes no claim; every value the record does hold must equal the commit record's copy.
        const auto differs = [](const std::string& event, const std::string& record) {
            return record != kUnknownProvenance && event != record;
        };
        if (differs(build->compiler, m.build.compiler) || differs(build->fpMode, m.build.fpMode) ||
            differs(build->buildType, m.build.buildType) || differs(build->engineVersion, m.build.engineVersion))
            return mismatch("build differs");
        m.build = std::move(*build);
    }
    if (p.contains("recall")) {  // MG-3053: the stored input must still match its hash, on a compile only
        const Json& o = p["recall"];
        if (!o.isObject() || o.asObject().size() != 3 || !o["input"].isString() || !o["source"].isString() ||
            !o["event_digest"].isString() || m.operation != "mgl_compile")
            return mismatch("invalid compile recall");
        auto text = reader.blobs().get(o["input"].asString(), BlobKind::Draft);  // verified: a changed byte fails here
        if (!text.ok()) return mismatch("the compiled input differs from its recorded hash");
        RecallRecord recall{text.value(), o["input"].asString(), o["source"].asString(), o["event_digest"].asString()};
        if (!validateCompileRecall(CompileRecall{recall.input, recall.source}).ok() || recall.eventDigest.size() != 64)
            return mismatch("invalid compile recall");
        m.recall = std::move(recall);
    }
    if (p.contains("history")) {
        const Json& h = p["history"];
        auto names = [&](const Json& ref, bool nullable) {
            if (ref.isNull()) return nullable;
            auto id = optRevision(ref);
            return id && findRevision(reader, *id).ok();
        };
        if (!h.isObject() || h.asObject().size() != 3 || !h.contains("undo") || !h.contains("redo") || !h.contains("push"))
            return mismatch("damaged undo record");
        const Json& push = h["push"];
        if (!names(h["undo"], true) || !names(h["redo"], true) || !push.isObject() || push.asObject().size() != 3 ||
            !names(push["value"], false) || !push.contains("next") || !names(push["next"], true) || !push["depth"].isNumber() ||
            push["depth"].asInt(0) < 1)
            return mismatch("damaged undo record");
    }
    if (!p.contains("meta")) {
        m.recorded = false;  // saved before MG-378: derived from the record and the recorded operation
        return m;
    }
    m.recorded = true;
    if (p["author_type"].asString() != actorKindName(m.authorType) || p["role"].asString() != m.role) return mismatch("author type differs");
    if (!m.baseRevision || p["base_revision"].asString() != m.baseRevision->str()) return mismatch("base revision differs");
    if (p["base_hash"].asString() != *m.baseHash) return mismatch("base hash differs");
    if (p["result_hash"].asString() != r.envelopeHash) return mismatch("result hash differs");
    const Json& merged = p["merge_parents"];
    if (!merged.isArray() || merged.size() != m.mergeParents.size()) return mismatch("merge parents differ");
    for (std::size_t i = 0; i < m.mergeParents.size(); ++i)
        if (merged.asArray()[i].asString() != m.mergeParents[i].str()) return mismatch("merge parents differ");
    if (p["target"].isString()) {
        auto t = parseRevision(p["target"].asString());
        if (!t.ok()) return mismatch("malformed target");
        m.target = t.value();
    }
    if (p["provider"].isObject()) {
        ProviderRef pr{p["provider"]["profile"].asString(), p["provider"]["model"].asString()};
        if (!validateProviderRef(pr).ok()) return mismatch("invalid provider labels");
        m.provider = std::move(pr);
    }
    if (p.contains("plan_origin")) {  // MG-1236
        const Json& o = p["plan_origin"];
        if (!o.isObject() || o.asObject().size() != 2 || !o["model"].isString() || !o["audit_id"].isNumber()) return mismatch("invalid plan origin");
        PlanOrigin po{o["model"].asString(), o["audit_id"].asInt()};
        if (!validatePlanOrigin(po).ok() || m.operation != "mgl_compile") return mismatch("invalid plan origin");
        m.planOrigin = std::move(po);
    }
    if (p.contains("draft_source")) {  // MG-2887
        const Json& o = p["draft_source"];
        if (!o.isObject() || o.asObject().size() != 2 || !o["revision"].isString() || !o["hash"].isString() ||
            o["hash"].asString().empty() || m.operation != "approval")
            return mismatch("invalid draft source");
        auto draftId = parseRevision(o["revision"].asString());
        if (!draftId.ok()) return mismatch("invalid draft source");
        auto d = reader.revision(draftId.value());
        if (!d.ok()) return d.error();
        if (d.value() && d.value()->envelopeHash != o["hash"].asString()) return mismatch("draft source hash differs");
        m.draftSource = DraftSource{draftId.value(), o["hash"].asString()};
        // MG-4319: edited means that the music differs. The hash also differs for a lock or the song's copy of the plan text.
        if (m.draftSource->hash != m.resultHash) {
            auto draft = d.value() ? loadEnvelope(reader, *d.value()) : Result<RevisionEnvelope>::fail("ws.service.revision", "no such draft");
            auto approved = loadEnvelope(reader, r);
            m.editedKnown = draft.ok() && approved.ok();
            m.editedBeforeApproval = m.editedKnown && !sameMusic(draft.value().score, approved.value().score);
        }
    }
    return m;
}

Result<UndoState> WorkspaceService::undoState(std::string_view branch) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto& reader = *rd.value();
    auto b = findBranch(reader, branch);
    if (!b.ok()) return b.error();
    auto head = headOf(reader, b.value());
    if (!head.ok()) return head.error();
    auto hist = branchHistory(reader, b.value(), head.value());
    if (!hist.ok()) return hist.error();
    UndoState st;
    if (hist->undo) {
        auto n = undoNodeOf(reader, *hist->undo);
        if (!n.ok()) return n.error();
        st.undoTarget = n->value;
        st.undoDepth = static_cast<std::size_t>(n->depth);
    }
    if (hist->redo) {
        auto n = undoNodeOf(reader, *hist->redo);
        if (!n.ok()) return n.error();
        st.redoTarget = n->value;
        st.redoDepth = static_cast<std::size_t>(n->depth);
    }
    return st;
}

Result<std::string> normalizeVersionName(std::string_view name) {
    using R = Result<std::string>;
    std::size_t b = 0, e = name.size();
    while (b < e && name[b] == ' ') ++b;
    while (e > b && name[e - 1] == ' ') --e;
    std::string out(name.substr(b, e - b));
    if (out.empty() || out.size() > kMaxVersionNameBytes) return R::fail("ws.version.name", "version names are 1..128 bytes");
    if (hasControl(out)) return R::fail("ws.version.name", "version names cannot contain control characters");
    if (!validUtf8(out)) return R::fail("ws.version.name", "version names must be valid UTF-8");
    return out;
}

Result<NamedVersion> WorkspaceService::nameVersion(std::string_view revision, std::string_view name, const Actor& caller) {
    using R = Result<NamedVersion>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (caller.kind != ActorKind::User) return R::fail("ws.service.not_permitted", "only the person names versions");
    auto clean = normalizeVersionName(name);
    if (!clean.ok()) return clean.error();
    auto rid = parseRevision(revision);
    if (!rid.ok()) return R::fail("ws.service.revision", "malformed revision id");
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    auto& w = *tx.value();
    auto rec = findRevision(w, rid.value());
    if (!rec.ok()) return rec.error();
    // Uniqueness is decided inside the single write transaction (a concurrent naming is serialized behind it).
    auto active = activeNames(w, info_.id);
    if (!active.ok()) return active.error();
    const std::string key = asciiLower(clean.value());
    for (const auto& n : active.value())
        if (asciiLower(n.name) == key)
            return R::fail("ws.version.exists", "the name '" + n.name + "' already names " + n.revision.str() + "; remove it first");
    NamedVersion out{clean.value(), rec->id, rec->envelopeHash, caller.label(), now(), evtId.value()};
    Json j = Json::object();
    j["actor"] = Json(out.author);
    j["name"] = Json(out.name);
    j["revision"] = Json(out.revision.str());
    j["envelope_hash"] = Json(out.envelopeHash);
    EventRecord ev{out.event, "version.named", info_.id.str(), j.dump(), out.createdAt};
    if (auto st = w.appendEvent(ev); !st.ok()) return st.error();
    if (auto st = w.commit(); !st.ok()) return st.error();
    return out;
}

Status WorkspaceService::removeVersionName(std::string_view name, const Actor& caller) {
    if (store_->readOnly()) return Status::fail("ws.service.read_only", "workspace is open read-only");
    if (caller.kind != ActorKind::User) return Status::fail("ws.service.not_permitted", "only the person removes version names");
    auto clean = normalizeVersionName(name);
    if (!clean.ok()) return clean.error();
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return Status::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    auto& w = *tx.value();
    auto active = activeNames(w, info_.id);
    if (!active.ok()) return active.error();
    const std::string key = asciiLower(clean.value());
    auto it = std::find_if(active->begin(), active->end(), [&](const NamedVersion& n) { return asciiLower(n.name) == key; });
    if (it == active->end()) return Status::fail("ws.version.unknown", "no version is named '" + clean.value() + "'");
    Json j = Json::object();
    j["actor"] = Json(caller.label());
    j["name"] = Json(it->name);
    j["revision"] = Json(it->revision.str());
    EventRecord ev{evtId.value(), "version.unnamed", info_.id.str(), j.dump(), now()};
    if (auto st = w.appendEvent(ev); !st.ok()) return st.error();
    return w.commit();
}

Result<std::vector<NamedVersion>> versionNamesOf(StoreReader& rd, const WorkspaceId& workspace) { return activeNames(rd, workspace); }

Result<std::vector<NamedVersion>> WorkspaceService::namedVersions() {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return activeNames(*rd.value(), info_.id);
}

Result<NamedVersion> WorkspaceService::findVersionName(std::string_view name) {
    using R = Result<NamedVersion>;
    auto clean = normalizeVersionName(name);
    if (!clean.ok()) return clean.error();
    auto all = namedVersions();
    if (!all.ok()) return all.error();
    const std::string key = asciiLower(clean.value());
    for (const auto& n : all.value())
        if (asciiLower(n.name) == key) return n;
    return R::fail("ws.version.unknown", "no version is named '" + clean.value() + "'");
}

Result<Snapshot> WorkspaceService::snapshotNamed(std::string_view name) {
    using R = Result<Snapshot>;
    auto n = findVersionName(name);
    if (!n.ok()) return n.error();
    auto snap = snapshotAt(n->revision.str());
    if (!snap.ok()) return snap.error();
    if (snap->revision.envelopeHash != n->envelopeHash)
        return R::fail("ws.version.content", "version '" + n->name + "' no longer has the content it was named with");
    return snap;
}

}  // namespace mg::ws

namespace mg::ws {
// MG-388: candidate promotion to a named alternative (one transaction).
// MG-2011: not guarded against rejected candidates on purpose: keeping one as a named alternative never changes main and
// the passed MG-509 contract allows it (the rejection stays); only promotion into a branch is refused.
Result<PromotionResult> WorkspaceService::promoteCandidate(const PromotionRequest& req, const Actor& caller) {
    using R = Result<PromotionResult>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (auto s = checkActor(caller); !s.ok()) return s.error();
    if (caller.kind != ActorKind::User) return R::fail("ws.service.not_permitted", "only the person promotes candidates");
    if (req.rationale.size() > kMaxReasonBytes) return R::fail("ws.service.text", "the rationale is limited to 2000 bytes");
    const std::string& name = req.alternativeName;
    if (name.empty() || name.size() > kMaxBranchNameBytes || hasControl(name))
        return R::fail("ws.service.name", "branch names are 1..128 bytes without control characters");
    std::optional<std::string> versionName;
    if (!req.versionName.empty()) {
        auto clean = normalizeVersionName(req.versionName);
        if (!clean.ok()) return clean.error();
        versionName = clean.value();
    }
    auto rid = parseRevision(req.candidate);
    if (!rid.ok()) return R::fail("ws.service.revision", "malformed revision id");
    auto branchId = ids_->next<IdKind::Branch>();
    auto decisionId = ids_->next<IdKind::Decision>();
    auto e1 = ids_->next<IdKind::Event>();
    auto e2 = ids_->next<IdKind::Event>();
    auto e3 = ids_->next<IdKind::Event>();
    for (const auto* st : {&e1, &e2, &e3})
        if (!st->ok()) return st->error();
    if (!branchId.ok()) return branchId.error();
    if (!decisionId.ok()) return decisionId.error();
    auto tx = store_->write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    auto& w = *tx.value();
    auto cand = findRevision(w, rid.value());
    if (!cand.ok()) return cand.error();
    const RevisionRecord& c = cand.value();
    if (c.author.rfind("agent:", 0) != 0)
        return R::fail("ws.promote.candidate", "version " + c.id.str() + " was not proposed by an assistant (author " + c.author + ")");
    if (c.envelopeHash != req.candidateHash)
        return R::fail("ws.promote.hash", "version " + c.id.str() + " does not have the content that was chosen; refresh the candidate list");
    if (auto env = loadEnvelope(w, c); !env.ok()) return env.error();  // never promote content that cannot be verified
    if (req.recordHash) {
        auto bytes = w.blobs().get(*req.recordHash, BlobKind::Candidate);
        if (!bytes.ok()) return R::fail("ws.promote.record", "the candidate record cannot be read (" + bytes.error().code + ")");
        auto j = Json::parse(bytes.value(), Json::ownTextLimits(kMaxBlobBytes));
        if (!j.ok() || !j->isObject() || j.value()["candidateRevision"].asString() != c.id.str() ||
            j.value()["candidateHash"].asString() != c.envelopeHash)
            return R::fail("ws.promote.record", "the candidate record names another version or content");
    }
    auto all = w.branches();
    if (!all.ok()) return all.error();
    const std::string key = asciiLower(name);
    for (const auto& b : all.value())
        if (asciiLower(b.name) == key) return R::fail("ws.service.name", "a branch named '" + b.name + "' already exists");
    if (versionName) {
        auto active = activeNames(w, info_.id);
        if (!active.ok()) return active.error();
        const std::string vkey = asciiLower(*versionName);
        for (const auto& n : active.value())
            if (asciiLower(n.name) == vkey)
                return R::fail("ws.version.exists", "the name '" + n.name + "' already names " + n.revision.str() + "; remove it first");
    }
    const UtcTime t = now();
    BranchRecord rec{branchId.value(), name, BranchKind::Alternative, c.id, c.id, false, t};
    if (auto s = w.insertBranch(rec); !s.ok()) return s.error();
    Json source = Json::object();
    source["candidate"] = Json(c.id.str());
    EventRecord created{e1.value(), "branch.created", rec.id.str(),
                        eventPayload(caller, {{"branch", Json(rec.id.str())}, {"from", Json(c.id.str())},
                                              {"kind", Json(std::string(branchKindName(BranchKind::Alternative)))},
                                              {"envelope_hash", Json(c.envelopeHash)}, {"source", source}}),
                        t};
    if (auto s = w.appendEvent(created); !s.ok()) return s.error();
    PromotionResult out{rec, decisionId.value(), e3.value(), std::nullopt, c.id, c.envelopeHash};
    if (versionName) {
        NamedVersion nv{*versionName, c.id, c.envelopeHash, caller.label(), t, e2.value()};
        Json j = Json::object();
        j["actor"] = Json(nv.author);
        j["name"] = Json(nv.name);
        j["revision"] = Json(nv.revision.str());
        j["envelope_hash"] = Json(nv.envelopeHash);
        if (auto s = w.appendEvent(EventRecord{nv.event, "version.named", info_.id.str(), j.dump(), t}); !s.ok()) return s.error();
        out.name = nv;
    }
    DecisionRecord d;
    d.id = decisionId.value();
    d.kind = DecisionKind::Promote;
    d.baseRevision = c.parents.empty() ? c.id : c.parents.front();
    d.resultRevision = c.id;
    d.actor = caller.label();
    d.rationale = req.rationale.empty() ? "promoted to alternative " + name : req.rationale;
    d.createdAt = t;
    if (auto s = w.insertDecision(d); !s.ok()) return s.error();
    Json p = Json::object();
    p["schema"] = Json(kPromotionSchema);
    p["mode"] = Json("alternative");
    p["actor"] = Json(caller.label());
    p["candidate"] = Json(c.id.str());
    p["candidate_hash"] = Json(c.envelopeHash);
    p["candidate_author"] = Json(c.author);
    p["branch"] = Json(rec.id.str());
    p["decision"] = Json(d.id.str());
    if (req.recordHash) p["record"] = Json(*req.recordHash);
    if (versionName) p["version_name"] = Json(*versionName);
    if (auto s = w.appendEvent(EventRecord{out.event, kCandidatePromotedEvent, c.id.str(), p.dump(), t}); !s.ok()) return s.error();
    if (auto s = writeMarksThatFollow(w, out.branch, caller); !s.ok()) return s.error();  // MG-4303
    if (auto s = w.commit(); !s.ok()) return s.error();
    return out;
}
}  // namespace mg::ws

namespace mg::ws {
// MG-389: explicit, previewed cleanup of unreferenced assistant candidates (one transaction).
Result<CleanupPlan> WorkspaceService::cleanupCandidates(const std::vector<RevisionId>& revisions, std::string_view code, const Actor& caller,
                                                        bool loseLeftOver) {
    using R = Result<CleanupPlan>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (auto s = checkActor(caller); !s.ok()) return s.error();
    if (caller.kind != ActorKind::User) return R::fail("ws.service.not_permitted", "only the person removes candidates");
    if (revisions.empty()) return R::fail("ws.cleanup.empty", "choose at least one candidate to remove");
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    auto& w = *tx.value();
    // The plan is recomputed inside the single write transaction: what is removed is exactly what was previewed.
    auto plan = previewCleanup(w, revisions, loseLeftOver);
    if (!plan.ok()) return plan.error();
    if (plan->code != code)
        return R::fail("ws.cleanup.changed", "the workspace changed since the preview; preview the cleanup again");
    std::vector<RevisionRecord> removed;
    for (const auto& id : plan->revisions) {
        auto r = findRevision(w, id);
        if (!r.ok()) return r.error();
        removed.push_back(r.value());
    }
    // Versions first (each clears its own branch's pointers), then their branches, then content only they used.
    for (const auto& r : removed)
        if (auto s = w.deleteRevision(r.id); !s.ok()) return Error{s.error().code, std::string("removing version ") + r.id.str() + ": " + s.error().message};
    for (const auto& b : plan->branches)
        if (auto s = w.deleteBranch(b); !s.ok()) return Error{s.error().code, std::string("removing branch ") + b.str() + ": " + s.error().message};
    for (const auto& h : plan->blobs)
        if (auto s = w.deleteBlob(h); !s.ok()) return Error{s.error().code, std::string("removing content ") + h + ": " + s.error().message};
    Json branches = Json::array(), versions = Json::array();
    for (std::size_t i = 0; i < plan->branches.size(); ++i) {
        Json b = Json::object();
        b["id"] = Json(plan->branches[i].str());
        branches.push(std::move(b));
    }
    for (const auto& r : removed) {
        Json v = Json::object();
        v["id"] = Json(r.id.str());
        v["envelope_hash"] = Json(r.envelopeHash);
        v["author"] = Json(r.author);
        v["sequence"] = Json(static_cast<std::int64_t>(r.sequence));
        versions.push(std::move(v));
    }
    Json names = Json::array();
    for (const auto& n : plan->branchNames) names.push(Json(n));
    Json blobs = Json::array();
    for (const auto& h : plan->blobs) blobs.push(Json(h));
    Json p = Json::object();
    p["schema"] = Json(kCleanupSchema);
    p["actor"] = Json(caller.label());
    p["branches"] = branches;
    p["branch_names"] = names;
    p["revisions"] = versions;
    p["blobs"] = blobs;
    p["freed_bytes"] = Json(static_cast<std::int64_t>(plan->freedBytes));
    p["code"] = Json(plan->code);
    if (!plan->losses.empty()) p["left_over_drafts"] = Json(static_cast<std::int64_t>(plan->losses.size()));  // MG-4263: said yes to
    p["note"] = Json("removed at the person's request; earlier backups may still contain these candidates");
    if (auto s = w.appendEvent(EventRecord{evtId.value(), kHistoryCleanupEvent, info_.id.str(), p.dump(), now()}); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return plan;
}
}  // namespace mg::ws
