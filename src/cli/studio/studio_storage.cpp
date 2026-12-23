// MG-4263 (FR-013): `studio storage cleanup`, the command line of the window's "Storage and cleanup" list (MG-389). Without
// options it lists the assistants' drafts with why each is kept; --drafts previews the removal of some of them; --confirm
// with the code of that preview removes exactly those. A draft that was merged only in part names the changes that only it
// holds, and is removed only with --lose-unmerged as well: a yes of its own, beside the code. The functions are the
// window's (ws::cleanupCandidates, ws::previewCleanup, WorkspaceService::cleanupCandidates). Offline; no provider.
// Contract: specs/4263-mg-4263-limited-merge-keeps-the-rest/contracts/merge-rest.md. Qt-free.
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "studio_core.h"

#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/store.h"

namespace mg::studio {

namespace {

Json parsed(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

Json leftOverJson(const ws::LeftOver& l) {
    Json parts = Json::array();
    for (const ws::RestPart& p : l.rest.parts) {
        Json o = Json::object();
        o["track"] = Json(static_cast<std::int64_t>(p.track));
        o["bars"] = Json(p.track ? std::to_string(p.fromBar) + "-" + std::to_string(p.toBar) : std::string());
        o["changes"] = Json(static_cast<std::int64_t>(p.changes));
        parts.push(std::move(o));
    }
    Json items = Json::array();
    for (const std::string& item : l.rest.items) items.push(Json(item));
    Json j = Json::object();
    j["not_in"] = Json(l.into);
    j["items"] = std::move(items);
    j["parts"] = std::move(parts);
    j["text"] = Json(ws::leftOverText(l));
    if (!l.rest.unknown.empty()) j["unknown"] = Json(l.rest.unknown);
    return j;
}

Json draftJson(const ws::CleanupCandidate& c) {
    Json reasons = Json::array();
    for (const std::string& r : c.reasons) reasons.push(Json(r));
    Json j = Json::object();
    j["revision"] = Json(c.revision.str());
    j["branch"] = Json(c.branchName);
    j["role"] = Json(c.role);
    j["rejected"] = Json(c.rejected);
    j["removable"] = Json(c.eligible);
    j["reasons"] = std::move(reasons);
    if (c.leftOver) j["left_over"] = leftOverJson(*c.leftOver);
    return j;
}

Json planJson(const ws::CleanupPlan& plan) {
    Json revisions = Json::array(), branches = Json::array(), losses = Json::array();
    for (const ws::RevisionId& r : plan.revisions) revisions.push(Json(r.str()));
    for (const std::string& b : plan.branchNames) branches.push(Json(b));
    for (const ws::CleanupLoss& l : plan.losses) {
        Json o = Json::object();
        o["revision"] = Json(l.revision.str());
        o["branch"] = Json(l.branchName);
        o["left_over"] = leftOverJson(l.leftOver);
        losses.push(std::move(o));
    }
    Json j = Json::object();
    j["revisions"] = std::move(revisions);
    j["branches"] = std::move(branches);
    j["content_items"] = Json(static_cast<std::int64_t>(plan.blobs.size()));
    j["freed_bytes"] = Json(static_cast<std::int64_t>(plan.freedBytes));
    j["losses"] = std::move(losses);
    j["code"] = Json(plan.code);
    return j;
}

// The drafts named in --drafts: version ids or branch names, separated by commas.
Result<std::vector<ws::RevisionId>> namedDrafts(const std::string& text, const std::vector<ws::CleanupCandidate>& known) {
    std::vector<ws::RevisionId> out;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t comma = text.find(',', start);
        const std::string name = text.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        start = comma == std::string::npos ? text.size() + 1 : comma + 1;
        bool found = false;
        for (const ws::CleanupCandidate& c : known)
            if (!found && (c.revision.str() == name || c.branchName == name)) {
                out.push_back(c.revision);
                found = true;
            }
        if (!found)
            return Error{"studio.usage.cleanup", "'" + name + "' is no assistant's draft of this song (studio storage cleanup lists them); nothing was removed"};
    }
    return out;
}

Result<Json> cmdStorageCleanup(Invocation& inv) {
    const Json& p = inv.params;
    const bool confirm = p["confirm"].isString(), loseUnmerged = p["lose_unmerged"].asBool(false);
    if (!p["drafts"].isString() && (confirm || loseUnmerged))
        return Error{"studio.usage.cleanup", "--confirm and --lose-unmerged need --drafts, the drafts to remove; nothing was removed"};
    Json out = Json::object();
    std::vector<ws::RevisionId> chosen;
    {
        auto rd = inv.service.store().read();
        if (!rd.ok()) return rd.error();
        const auto drafts = ws::cleanupCandidates(*rd.value());
        if (!drafts.ok()) return drafts.error();
        Json rows = Json::array();
        for (const ws::CleanupCandidate& c : drafts.value()) rows.push(draftJson(c));
        out["drafts"] = std::move(rows);
        out["removed"] = Json(false);
        if (!p["drafts"].isString()) return out;
        auto named = namedDrafts(p["drafts"].asString(), drafts.value());
        if (!named.ok()) return named.error();
        chosen = std::move(named).take();
        if (!confirm) {
            const auto plan = ws::previewCleanup(*rd.value(), chosen, true);  // a preview names what would be lost
            if (!plan.ok()) return plan.error();
            out["plan"] = planJson(plan.value());
            out["needs_lose_unmerged"] = Json(!plan->losses.empty());
            return out;
        }
    }
    const auto done = inv.service.cleanupCandidates(chosen, p["confirm"].asString(), ws::Actor::cli(inv.allowLockOverride, ws::detectedCliDriver()), loseUnmerged);
    if (!done.ok()) return done.error();
    out["plan"] = planJson(done.value());
    out["needs_lose_unmerged"] = Json(!done->losses.empty());
    out["removed"] = Json(!inv.dryRun);  // --dry-run works on a copy: nothing is gone
    return out;
}

const char* kParams = R"js({"type": "object", "additionalProperties": false, "properties": {
    "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch name or id, default main (only for the revision named in the answer)"},
    "drafts": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "drafts to remove: version ids or branch names, separated by commas; without --confirm only a preview"},
    "confirm": {"type": "string", "minLength": 64, "maxLength": 64, "description": "the code of the preview; removes exactly those drafts, for good"},
    "lose_unmerged": {"type": "boolean", "description": "a yes of its own to losing changes that were never merged (--lose-unmerged)"}}})js";

const char* kOutput = R"js({"type": "object", "required": ["drafts", "removed"], "properties": {
    "drafts": {"type": "array", "items": {"type": "object", "required": ["revision", "branch", "role", "rejected", "removable", "reasons"], "properties": {
        "revision": {"type": "string"}, "branch": {"type": "string"}, "role": {"type": "string"}, "rejected": {"type": "boolean"},
        "removable": {"type": "boolean"}, "reasons": {"type": "array", "items": {"type": "string"}},
        "left_over": {"type": "object", "description": "MG-4263: only for a draft that was taken in part: the changes that only it holds", "required": ["not_in", "items", "parts", "text"], "properties": {
            "not_in": {"type": "string"}, "items": {"type": "array", "items": {"type": "string"}},
            "parts": {"type": "array", "items": {"type": "object", "properties": {"track": {"type": "integer"}, "bars": {"type": "string"}, "changes": {"type": "integer"}}}},
            "text": {"type": "string"}, "unknown": {"type": "string"}}}}}},
    "plan": {"type": "object", "required": ["revisions", "branches", "content_items", "freed_bytes", "losses", "code"], "properties": {
        "revisions": {"type": "array", "items": {"type": "string"}}, "branches": {"type": "array", "items": {"type": "string"}},
        "content_items": {"type": "integer"}, "freed_bytes": {"type": "integer"},
        "losses": {"type": "array", "items": {"type": "object", "properties": {"revision": {"type": "string"}, "branch": {"type": "string"}, "left_over": {"type": "object"}}}},
        "code": {"type": "string"}}},
    "needs_lose_unmerged": {"type": "boolean"}, "removed": {"type": "boolean"}}})js";

}  // namespace

void addStorageCommands(Registry& r) {
    CommandRow row{"storage cleanup",
                   "assistants' drafts and why each is kept; --drafts previews their removal, --confirm CODE removes them for good (changes never merged only with --lose-unmerged)",
                   [](const Json& params) { return params["confirm"].isString(); },
                   false,
                   {0, 1, 2, 3, 4, 5, 7},
                   cmdStorageCleanup};
    CatalogInfo c;
    c.params = parsed(kParams);
    c.output = parsed(kOutput);
    c.sideEffect = "write";
    c.examples = {{{"studio", "storage", "cleanup", "--input", "{song}", "--json"}, 0, "the assistants' drafts of the song (none in a new one)"}};
    row.catalog = std::move(c);
    r.add(std::move(row));
}

}  // namespace mg::studio
