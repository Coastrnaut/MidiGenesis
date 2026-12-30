// Portable history (MG-390). Contract: specs/390-mg-390-portable-history/contracts/history-manifest.md.
#include "midigenesis/workspace/history_manifest.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/revision_provenance.h"

namespace mg::ws {
namespace {

constexpr std::size_t kAllEvents = 1000000;

std::string lowerAscii(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

Json bodyJson(const HistoryManifest& m) {
    Json j = Json::object();
    j["schema"] = Json(kHistoryManifestSchema);
    Json branches = Json::array();
    for (const auto& b : m.branches) {
        Json o = Json::object();
        o["id"] = Json(b.id);
        o["name"] = Json(b.name);
        o["kind"] = Json(b.kind);
        o["head"] = Json(b.head);
        o["forked_from"] = Json(b.forkedFrom);
        o["archived"] = Json(b.archived);
        branches.push(std::move(o));
    }
    j["branches"] = branches;
    Json revisions = Json::array();
    for (const auto& r : m.revisions) {
        Json o = Json::object();
        o["id"] = Json(r.id);
        o["sequence"] = Json(static_cast<std::int64_t>(r.sequence));
        o["branch"] = Json(r.branch);
        Json parents = Json::array();
        for (const auto& p : r.parents) parents.push(Json(p));
        o["parents"] = parents;
        o["envelope"] = Json(r.envelope);
        o["score"] = Json(r.score);
        o["plan"] = Json(r.plan);
        o["constraints"] = Json(r.constraints);
        o["locks"] = Json(r.locks);
        o["author"] = Json(r.author);
        if (!r.engine.empty()) o["engine"] = Json(r.engine);  // absent = unknown, so older descriptions keep their digest
        if (r.compiler != kUnknownProvenance) o["compiler"] = Json(r.compiler);  // MG-645, absent = unknown
        if (r.fpMode != kUnknownProvenance) o["fp_mode"] = Json(r.fpMode);
        if (r.buildType != kUnknownProvenance) o["build_type"] = Json(r.buildType);
        revisions.push(std::move(o));
    }
    j["revisions"] = revisions;
    Json names = Json::array();
    for (const auto& n : m.names) {
        Json o = Json::object();
        o["name"] = Json(n.name);
        o["revision"] = Json(n.revision);
        names.push(std::move(o));
    }
    j["names"] = names;
    Json removed = Json::array();
    for (auto s : m.removedSequences) removed.push(Json(static_cast<std::int64_t>(s)));
    j["removed_sequences"] = removed;
    Json objects = Json::array();
    for (const auto& h : m.objects) objects.push(Json(h));
    j["objects"] = objects;
    return j;
}

std::string digestOf(const HistoryManifest& m) { return sha256Hex(bodyJson(m).dump()); }

}  // namespace

Result<HistoryManifest> buildHistoryManifest(StoreReader& rd) {
    HistoryManifest m;
    auto branches = rd.branches();
    if (!branches.ok()) return branches.error();
    for (const auto& b : branches.value())
        m.branches.push_back({b.id.str(), b.name, std::string(branchKindName(b.kind)), b.head ? b.head->str() : std::string(),
                              b.forkedFrom ? b.forkedFrom->str() : std::string(), b.archived});
    std::sort(m.branches.begin(), m.branches.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
    auto graph = RevisionGraph::load(rd);
    if (!graph.ok()) return graph.error();
    std::set<std::string> objects;
    for (const auto& r : graph.value().records()) {
        HistoryRevisionEntry e{r.id.str(), r.sequence, r.branch.str(), {}, r.envelopeHash, r.scoreHash,
                               r.planHash.value_or(std::string()), r.constraintHash, r.lockHash, r.author,
                               r.engineVersion.value_or(std::string()), r.buildCompiler, r.buildFpMode, r.buildType};
        for (const auto& p : r.parents) e.parents.push_back(p.str());
        objects.insert({r.envelopeHash, r.scoreHash, r.constraintHash, r.lockHash});
        if (r.planHash) objects.insert(*r.planHash);
        m.revisions.push_back(std::move(e));
    }
    m.removedSequences.assign(graph.value().removedSequences().begin(), graph.value().removedSequences().end());
    auto ws = rd.workspace();
    if (!ws.ok()) return ws.error();
    if (ws.value()) {
        auto events = rd.eventsFor(ws.value()->id.str());
        if (!events.ok()) return events.error();
        std::map<std::string, HistoryNameEntry> names;  // lower-case name -> entry (fold of the naming records)
        for (const auto& e : events.value()) {
            if (e.kind != "version.named" && e.kind != "version.unnamed") continue;
            auto j = Json::parse(e.payload);
            if (!j.ok() || !j->isObject()) continue;
            const std::string name = j.value()["name"].asString();
            if (e.kind == "version.unnamed") names.erase(lowerAscii(name));
            else names[lowerAscii(name)] = {name, j.value()["revision"].asString()};
        }
        for (const auto& [k, n] : names) m.names.push_back(n);
        std::sort(m.names.begin(), m.names.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    }
    // Candidate records (MG-363) and their patches, and promotion records (MG-388), when still stored.
    auto all = rd.events(kAllEvents);
    if (!all.ok()) return all.error();
    for (const auto& e : all.value()) {
        if (e.kind != "candidate.stored" && e.kind != "candidate.promoted") continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j->isObject() || !j.value()["record"].isString()) continue;
        const std::string record = j.value()["record"].asString();
        if (!rd.blobs().contains(record)) continue;
        objects.insert(record);
        auto bytes = rd.blobs().get(record, BlobKind::Candidate);
        if (!bytes.ok()) continue;
        auto rec = Json::parse(bytes.value(), Json::ownTextLimits(kMaxBlobBytes));
        if (rec.ok() && rec->isObject() && rec.value()["patchHash"].isString() && rd.blobs().contains(rec.value()["patchHash"].asString()))
            objects.insert(rec.value()["patchHash"].asString());
    }
    m.objects.assign(objects.begin(), objects.end());
    m.digest = digestOf(m);
    return m;
}

Json historyManifestToJson(const HistoryManifest& m) {
    Json j = bodyJson(m);
    j["digest"] = Json(m.digest);
    return j;
}

Result<HistoryManifest> historyManifestFromJson(const Json& j) {
    using R = Result<HistoryManifest>;
    auto bad = [](const std::string& why) { return R::fail("ws.backup.manifest", "the history description is malformed: " + why); };
    if (!j.isObject() || j["schema"].asString() != kHistoryManifestSchema) return bad("schema");
    for (const char* k : {"branches", "revisions", "names", "removed_sequences", "objects"})
        if (!j[k].isArray()) return bad(k);
    if (!j["digest"].isString()) return bad("digest");
    HistoryManifest m;
    for (const auto& b : j["branches"].asArray()) {
        if (!b.isObject() || !b["id"].isString() || !b["name"].isString() || !b["kind"].isString() || !b["head"].isString() ||
            !b["forked_from"].isString() || !b["archived"].isBool())
            return bad("branch");
        m.branches.push_back({b["id"].asString(), b["name"].asString(), b["kind"].asString(), b["head"].asString(),
                              b["forked_from"].asString(), b["archived"].asBool()});
    }
    for (const auto& r : j["revisions"].asArray()) {
        if (!r.isObject() || !r["id"].isString() || !r["sequence"].isInt() || r["sequence"].asInt() < 1 || !r["parents"].isArray() ||
            (r.contains("engine") && (!r["engine"].isString() || r["engine"].asString().empty())))
            return bad("revision");
        for (const char* k : {"compiler", "fp_mode", "build_type"})  // MG-645: present = a known 1..64 byte value
            if (r.contains(k) && (!r[k].isString() || r[k].asString().empty() || r[k].asString().size() > kMaxProvenanceBytes ||
                                  r[k].asString() == kUnknownProvenance))
                return bad("revision");
        HistoryRevisionEntry e{r["id"].asString(), static_cast<std::uint64_t>(r["sequence"].asInt()), r["branch"].asString(), {},
                               r["envelope"].asString(), r["score"].asString(), r["plan"].asString(), r["constraints"].asString(),
                               r["locks"].asString(), r["author"].asString(), r["engine"].asString(),
                               r.contains("compiler") ? r["compiler"].asString() : std::string(kUnknownProvenance),
                               r.contains("fp_mode") ? r["fp_mode"].asString() : std::string(kUnknownProvenance),
                               r.contains("build_type") ? r["build_type"].asString() : std::string(kUnknownProvenance)};
        for (const auto& p : r["parents"].asArray()) {
            if (!p.isString()) return bad("parent");
            e.parents.push_back(p.asString());
        }
        m.revisions.push_back(std::move(e));
    }
    for (const auto& n : j["names"].asArray()) {
        if (!n.isObject() || !n["name"].isString() || !n["revision"].isString()) return bad("name");
        m.names.push_back({n["name"].asString(), n["revision"].asString()});
    }
    for (const auto& s : j["removed_sequences"].asArray()) {
        if (!s.isInt() || s.asInt() < 1) return bad("removed sequence");
        m.removedSequences.push_back(static_cast<std::uint64_t>(s.asInt()));
    }
    for (const auto& h : j["objects"].asArray()) {
        if (!h.isString()) return bad("object");
        m.objects.push_back(h.asString());
    }
    m.digest = j["digest"].asString();
    if (digestOf(m) != m.digest) return R::fail("ws.backup.manifest", "the history description does not match its digest");
    return m;
}

Status verifyHistoryObjects(StoreReader& rd, const HistoryManifest& m) {
    for (const auto& h : m.objects) {
        auto bytes = rd.blobs().get(h);
        if (!bytes.ok())
            return Status::fail("ws.backup.mismatch", "a content object listed in the history is missing or damaged (" + bytes.error().code + ")");
    }
    return okStatus();
}

}  // namespace mg::ws
