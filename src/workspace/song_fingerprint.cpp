// MG-2534: song fingerprint for no-partial-write checks (see include/midigenesis/workspace/song_fingerprint.h).
#include "midigenesis/workspace/song_fingerprint.h"

#include <algorithm>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/region_locks.h"

namespace mg::ws {

std::string scoreFingerprint(const Composition& c) {
    Json tracks = Json::array();
    for (const auto& t : c.tracks) {
        std::vector<const Note*> notes;
        for (const auto& n : t.notes) notes.push_back(&n);
        std::sort(notes.begin(), notes.end(), [](const Note* a, const Note* b) { return a->id < b->id; });
        Json ns = Json::array();
        for (const Note* n : notes) {
            Json x = Json::array();
            x.push(static_cast<std::int64_t>(n->id));
            x.push(n->pitch);
            x.push(static_cast<std::int64_t>(n->start));
            x.push(static_cast<std::int64_t>(n->duration));
            x.push(n->velocity);
            x.push(n->locked);
            ns.push(std::move(x));
        }
        Json tj = Json::object();
        tj["id"] = static_cast<std::int64_t>(t.id);
        tj["name"] = t.name;
        tj["locked"] = t.locked;
        tj["notes"] = std::move(ns);
        tracks.push(std::move(tj));
    }
    Json chords = Json::array(), sections = Json::array(), regions = Json::array();
    for (const auto& ch : c.chords) chords.push(ch.locked);
    for (const auto& s : c.sections) sections.push(s.locked);
    if (auto rl = regionLocksOf(c); rl.ok())
        for (const auto& l : rl.value()) regions.push(regionLockJson(l));
    else
        regions.push(std::string("unreadable: ") + rl.error().code);
    Json j = Json::object();
    j["chords_locked"] = std::move(chords);
    j["region_locks"] = std::move(regions);
    j["sections_locked"] = std::move(sections);
    j["tracks"] = std::move(tracks);
    return j.dump();
}

Result<std::string> songFingerprint(WorkspaceService& service) {
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    std::vector<BranchRecord> bs = branches.value();
    std::sort(bs.begin(), bs.end(), [](const BranchRecord& a, const BranchRecord& b) { return a.name < b.name; });
    Json bj = Json::array();
    for (const auto& b : bs) {
        Json x = Json::object();
        x["archived"] = b.archived;
        x["head"] = b.head ? b.head->str() : std::string();
        x["kind"] = static_cast<std::int64_t>(b.kind);
        x["name"] = b.name;
        bj.push(std::move(x));
    }
    auto head = service.snapshot("main");
    if (!head.ok()) return head.error();
    Json j = Json::object();
    j["branches"] = std::move(bj);
    j["head"] = head.value().revision.id.str();
    j["score"] = scoreFingerprint(head.value().envelope.score);
    return j.dump();
}

}  // namespace mg::ws
