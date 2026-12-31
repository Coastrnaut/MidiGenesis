// Shared workspace command contract (MG-322). See include/midigenesis/workspace/commands.h and
// specs/322-mg-322-workspace-service-api/contracts/service-api.md.
#include "midigenesis/workspace/commands.h"

#include "midigenesis/workspace/cli_driver.h"

#include <functional>
#include <map>

#include "midigenesis/core/key_text.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"  // MG-4053: envelopeWithScore
#include "midigenesis/workspace/made_from.h"        // MG-4772
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/revision_provenance.h"

namespace mg::ws {

namespace {

struct CommandError {
    Error error;
};

[[noreturn]] void bad(const std::string& message) { throw CommandError{{"ws.command.param", message}}; }

const Json& param(const Json& params, const char* key) {
    const Json& v = params[key];
    if (v.isNull()) bad(std::string("missing parameter '") + key + "'");
    return v;
}
std::string str(const Json& params, const char* key) {
    const Json& v = param(params, key);
    if (!v.isString()) bad(std::string("parameter '") + key + "' must be a string");
    return v.asString();
}
std::string optStr(const Json& params, const char* key, const std::string& def = {}) {
    if (!params.contains(key) || params[key].isNull()) return def;
    return str(params, key);
}

// Returns the value by value (callers often pass temporaries, e.g. in range-for initializers).
template <class T>
T unwrap(Result<T> r) {
    if (!r.ok()) throw CommandError{r.error()};
    return std::move(r).take();
}

Json tokenJson(const RevisionToken& t) { return Json(t.str()); }

Json snapshotJson(const Snapshot& s) {
    Json j = Json::object();
    j["branch"] = branchToJson(s.branch);
    j["revision"] = s.revision.id.str();
    j["sequence"] = Json(s.revision.sequence);
    j["token"] = tokenJson(s.token);
    j["envelopeHash"] = s.revision.envelopeHash;
    j["planState"] = std::string(planStateName(s.envelope.planState));
    j["score"] = toJson(s.envelope.score);
    Json cs = Json::array();
    for (const auto& c : s.envelope.constraints) cs.push(orch::constraintToJson(c));
    j["constraints"] = cs;
    j["locks"] = orch::lockSummaryToJson(s.envelope.locks);
    return j;
}

Json commitJson(const CommitResult& c) {
    Json j = Json::object();
    j["revision"] = c.revision.str();
    j["sequence"] = Json(c.sequence);
    j["token"] = tokenJson(c.token);
    return j;
}

// Builds a ChangeRequest from parameters: the proposed version is the base version with an optional replacement
// score (an attached plan becomes detached with the reason, never recompiled) and optional constraints.
ChangeRequest changeFrom(WorkspaceService& svc, const Json& p) {
    ChangeRequest r;
    r.branch = str(p, "branch");
    r.baseToken = str(p, "base");
    auto kind = changeKindFromName(str(p, "kind"));
    if (!kind) bad("unknown change kind '" + p["kind"].asString() + "'");
    r.kind = *kind;
    r.reason = str(p, "reason");
    r.scope = optStr(p, "scope");
    // The base version's content; a stale base is reported by the service with the current token.
    const Snapshot s = unwrap(svc.snapshot(r.branch));
    RevisionEnvelope proposed = s.envelope;
    const bool hasScore = p.contains("score") && !p["score"].isNull(), hasMadeFrom = p.contains("madeFrom") && !p["madeFrom"].isNull();
    if (hasMadeFrom && !hasScore) bad("parameter 'madeFrom' says which version the score was made from; give it with 'score'");
    if (hasScore) {
        auto score = compositionFromJson(p["score"]);
        if (!score.ok()) bad("parameter 'score' is not a valid composition: " + score.error().message);
        Composition sent = std::move(score).take();
        // MG-4772: a base that is no longer the newest is refused by the service, as without 'madeFrom'.
        if (hasMadeFrom && r.baseToken == s.token.str()) unwrap(checkMadeFrom(svc, s, str(p, "madeFrom"), &sent));
        keepImportOrigin(sent, s.envelope.score);  // MG-4036: a sent score cannot make an imported song own
        // MG-4053: the studio edit's plan rule (envelopeWithScore), so the plan text never outlives an attached plan.
        proposed = unwrap(envelopeWithScore(s.envelope, std::move(sent), r.reason));
    }
    if (p.contains("constraints") && !p["constraints"].isNull()) {
        if (!p["constraints"].isArray()) bad("parameter 'constraints' must be an array");
        std::vector<orch::IntentConstraint> cs;
        for (const auto& c : p["constraints"].asArray()) {
            auto ic = orch::constraintFromJson(c);
            if (!ic) bad("parameter 'constraints' holds an invalid constraint");
            cs.push_back(*ic);
        }
        auto with = withConstraints(proposed, std::move(cs));
        proposed = unwrap(with);
    }
    r.proposed = std::move(proposed);
    if (p.contains("mergeParents") && !p["mergeParents"].isNull()) {
        if (!p["mergeParents"].isArray()) bad("parameter 'mergeParents' must be an array");
        for (const auto& m : p["mergeParents"].asArray()) {
            auto id = RevisionId::parse(m.asString());
            if (!id.ok()) bad("parameter 'mergeParents' holds an invalid revision id");
            r.mergeParents.push_back(id.value());
        }
    }
    return r;
}

using Handler = std::function<Json(WorkspaceService&, const Json&, const Actor&)>;

const std::map<std::string, Handler, std::less<>>& handlers() {
    static const std::map<std::string, Handler, std::less<>> h = {
        {"workspace.info",
         [](WorkspaceService& s, const Json&, const Actor&) {
             Json j = Json::object();
             j["id"] = s.info().id.str();
             j["title"] = s.info().title;
             j["createdAt"] = formatUtc(s.info().createdAt);
             j["schemaVersion"] = s.info().schemaVersion;
             j["readOnly"] = s.readOnly();
             return j;
         }},
        {"branch.list",
         [](WorkspaceService& s, const Json&, const Actor&) {
             Json arr = Json::array();
             for (const auto& b : unwrap(s.branches())) arr.push(branchToJson(b));
             Json j = Json::object();
             j["branches"] = arr;
             return j;
         }},
        {"branch.create",
         [](WorkspaceService& s, const Json& p, const Actor& a) {
             auto kind = branchKindFromName(str(p, "kind"));
             if (!kind) bad("unknown branch kind '" + p["kind"].asString() + "'");
             return branchToJson(unwrap(s.createBranch(str(p, "name"), *kind, str(p, "from"), a)));
         }},
        {"snapshot.read", [](WorkspaceService& s, const Json& p, const Actor&) { return snapshotJson(unwrap(s.snapshot(str(p, "branch")))); }},
        {"change.stage",
         [](WorkspaceService& s, const Json& p, const Actor& a) {
             const StagedChange st = unwrap(s.stage(changeFrom(s, p), a));
             Json j = Json::object();
             j["baseRevision"] = st.baseRevision.str();
             j["baseToken"] = tokenJson(st.baseToken);
             j["projectedHash"] = st.projectedHash;
             j["noop"] = st.noop;
             return j;
         }},
        {"change.commit", [](WorkspaceService& s, const Json& p, const Actor& a) { return commitJson(unwrap(s.commit(changeFrom(s, p), a))); }},
        {"revision.restore",
         [](WorkspaceService& s, const Json& p, const Actor& a) {
             auto kind = changeKindFromName(optStr(p, "kind", "restore"));
             if (!kind) bad("unknown restore kind");
             return commitJson(unwrap(s.restore(str(p, "branch"), str(p, "base"), str(p, "target"), *kind, str(p, "reason"), a)));
         }},
        {"history.list",
         [](WorkspaceService& s, const Json& p, const Actor&) {
             const Json& lim = param(p, "limit");
             if (!lim.isInt() || lim.asInt() < 1) bad("parameter 'limit' must be a positive integer");
             Json arr = Json::array();
             for (const auto& r : unwrap(s.history(str(p, "branch"), static_cast<std::size_t>(lim.asInt()))))
                 arr.push(revisionToJson(r.record, r.token));
             Json j = Json::object();
             j["revisions"] = arr;
             return j;
         }},
        {"checkpoint.create",
         [](WorkspaceService& s, const Json& p, const Actor& a) {
             auto reason = checkpointReasonFromName(str(p, "reason"));
             if (!reason) bad("unknown checkpoint reason");
             std::optional<std::string> draft;
             if (p.contains("draft") && !p["draft"].isNull()) draft = str(p, "draft");
             if (draft && checkpointDraftWithoutKeys(*draft) != *draft)  // MG-5023: said, as for a text typed in the window
                 throw CommandError{{"ws.draft.key_text", keyIssueText("draft")}};
             const CheckpointRecord c = unwrap(s.checkpoint(str(p, "branch"), *reason, std::move(draft), a));
             Json j = Json::object();
             j["id"] = c.id.str();
             j["revision"] = c.revision.str();
             j["reason"] = std::string(checkpointReasonName(c.reason));
             j["createdAt"] = formatUtc(c.createdAt);
             return j;
         }},
        {"checkpoint.latest",
         [](WorkspaceService& s, const Json& p, const Actor&) {
             const auto latest = unwrap(s.latestCheckpoint(str(p, "branch")));
             Json j = Json::object();
             if (!latest) {
                 j["checkpoint"] = Json();
                 j["draft"] = Json();
                 return j;
             }
             Json c = Json::object();
             c["id"] = latest->record.id.str();
             c["revision"] = latest->record.revision.str();
             c["reason"] = std::string(checkpointReasonName(latest->record.reason));
             c["createdAt"] = formatUtc(latest->record.createdAt);
             j["checkpoint"] = c;
             j["draft"] = latest->draft ? Json(checkpointDraftWithoutKeys(*latest->draft)) : Json();  // MG-5023: also one of an earlier version
             return j;
         }},
    };
    return h;
}

Json errorResponse(const Error& e) {
    Json j = Json::object();
    j["schema"] = kCommandSchema;
    j["ok"] = false;
    Json err = Json::object();
    err["code"] = e.code;
    err["message"] = e.message;
    j["error"] = err;
    return j;
}

}  // namespace

std::string_view hostName(Host h) {
    switch (h) {
        case Host::Cli: return "cli";
        case Host::Gui: return "gui";
        case Host::Mcp: return "mcp";
    }
    return "cli";
}

Actor hostActor(Host h, std::string agentRole) {
    if (h == Host::Mcp) return Actor::agent(std::move(agentRole));
    // RP-179 C07-R3: clears a lock only with --allow-lock-override; MG-1226: the real driver of this process.
    if (h == Host::Cli) return Actor::cli(false, detectedCliDriver());
    return Actor::user();
}

const std::vector<std::string_view>& commandNames() {
    static const std::vector<std::string_view> names = {"workspace.info",    "branch.list",   "branch.create",    "snapshot.read",
                                                        "change.stage",      "change.commit", "revision.restore", "history.list",
                                                        "checkpoint.create", "checkpoint.latest"};
    return names;
}

Json makeCommand(std::string_view name, Json params) {
    Json j = Json::object();
    j["schema"] = kCommandSchema;
    j["command"] = std::string(name);
    j["params"] = std::move(params);
    return j;
}

Json branchToJson(const BranchRecord& b) {
    Json j = Json::object();
    j["id"] = b.id.str();
    j["name"] = b.name;
    j["kind"] = std::string(branchKindName(b.kind));
    j["head"] = b.head ? Json(b.head->str()) : Json();
    j["forkedFrom"] = b.forkedFrom ? Json(b.forkedFrom->str()) : Json();
    j["archived"] = b.archived;
    j["createdAt"] = formatUtc(b.createdAt);
    return j;
}

Json revisionToJson(const RevisionRecord& r, const RevisionToken& token) {
    Json j = Json::object();
    j["id"] = r.id.str();
    j["sequence"] = Json(r.sequence);
    j["token"] = token.str();
    j["branch"] = r.branch.str();
    j["author"] = r.author;
    j["reason"] = r.reason;
    j["scope"] = r.scope;
    j["planState"] = std::string(planStateName(r.planState));
    j["engineVersion"] = r.engineVersion ? Json(*r.engineVersion) : Json();  // null = unknown (revision before schema 9)
    {  // MG-645: the build that produced the revision; each value a string, "unknown" when not recorded
        const auto p = revisionProvenance(r);
        Json prov = Json::object();
        prov["compiler"] = p.compiler;
        prov["fpMode"] = p.fpMode;
        prov["buildType"] = p.buildType;
        prov["engineVersion"] = p.engineVersion;
        j["provenance"] = prov;
    }
    j["createdAt"] = formatUtc(r.createdAt);
    Json parents = Json::array();
    for (const auto& p : r.parents) parents.push(p.str());
    j["parents"] = parents;
    return j;
}

Json executeCommand(WorkspaceService& service, const Json& request, const Actor& caller) {
    if (!request.isObject() || request["schema"].asString() != kCommandSchema)
        return errorResponse({"ws.command.schema", std::string("request must be an object with schema ") + kCommandSchema});
    const Json& cmd = request["command"];
    if (!cmd.isString()) return errorResponse({"ws.command.schema", "request has no command name"});
    auto it = handlers().find(cmd.asString());
    if (it == handlers().end()) return errorResponse({"ws.command.unknown", "unknown command '" + cmd.asString() + "'"});
    const Json& params = request["params"];
    if (!params.isNull() && !params.isObject()) return errorResponse({"ws.command.schema", "params must be an object"});
    try {
        // The caller is the host's binding; request fields naming a caller are never consulted.
        Json result = it->second(service, params.isNull() ? Json::object() : params, caller);
        Json j = Json::object();
        j["schema"] = kCommandSchema;
        j["ok"] = true;
        j["result"] = std::move(result);
        return j;
    } catch (const CommandError& e) {
        return errorResponse(e.error);
    }
}

}  // namespace mg::ws
