// MG-4263: the records of limited merges and the common version of an item. See include/midigenesis/workspace/merge_record.h.
#include "midigenesis/workspace/merge_record.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <limits>
#include <optional>
#include <utility>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/merge_numbers.h"

namespace mg::ws {

namespace {

constexpr const char* kRecordsName = "records";
const std::string kNote = "note:";

Json textsJson(const std::set<std::string>& texts) {
    JsonArray out;
    for (const std::string& t : texts) out.push_back(Json(t));
    return Json(std::move(out));
}

std::set<std::string> textsOf(const Json& list) {
    std::set<std::string> out;
    if (list.isArray())
        for (const Json& t : list.asArray())
            if (t.isString()) out.insert(t.asString());
    return out;
}

// The number of a "note:<number>" item.
std::optional<StableId> noteNumber(const std::string& item) {
    if (item.rfind(kNote, 0) != 0 || item.size() == kNote.size() || item.size() > kNote.size() + 18 ||
        item.find_first_not_of("0123456789", kNote.size()) != std::string::npos)
        return std::nullopt;
    return std::stoull(item.substr(kNote.size()));
}

// Notes as [first number, count], because a merge often settles hundreds of them.
Json recordJson(const MergeRecord& record) {
    std::set<StableId> notes;
    std::set<std::string> others;
    for (const std::string& item : record.items) {
        if (const auto number = noteNumber(item)) notes.insert(*number);
        else others.insert(item);
    }
    JsonArray ranges;
    for (auto it = notes.begin(); it != notes.end();) {
        const StableId first = *it;
        std::int64_t count = 0;
        while (it != notes.end() && *it == first + static_cast<StableId>(count)) {
            ++it;
            ++count;
        }
        ranges.push_back(Json(JsonArray{Json(static_cast<std::int64_t>(first)), Json(count)}));
    }
    Json out = Json::object();
    out["into"] = Json(record.into);
    out["from"] = Json(record.from);
    out["notes"] = Json(std::move(ranges));
    out["items"] = textsJson(others);
    out["gone"] = textsJson(record.gone);
    out["answered"] = textsJson(record.answered);
    if (record.complete) out["complete"] = Json(true);
    return out;
}

std::optional<MergeRecord> readRecord(const Json& stored, std::int64_t& room) {
    if (!stored.isObject()) return std::nullopt;
    MergeRecord record{stored["into"].asString(), stored["from"].asString(), textsOf(stored["items"]), textsOf(stored["gone"]),
                       textsOf(stored["answered"]), stored["complete"].asBool()};
    if (!RevisionId::parse(record.into).ok() || !RevisionId::parse(record.from).ok() || !stored["notes"].isArray()) return std::nullopt;
    for (const Json& range : stored["notes"].asArray()) {
        if (!range.isArray() || range.asArray().size() != 2) return std::nullopt;
        const Json &firstJson = range.asArray()[0], &countJson = range.asArray()[1];
        if (!firstJson.isInt() || !countJson.isInt()) return std::nullopt;
        const std::int64_t first = firstJson.asInt(), count = countJson.asInt();
        if (first < 1 || count < 1 || count > room || first > std::numeric_limits<std::int64_t>::max() - count) return std::nullopt;
        room -= count;
        for (std::int64_t k = 0; k < count; ++k) record.items.insert(kNote + std::to_string(first + k));
    }
    return record;
}

std::optional<Json> storedIn(const Composition& song) {
    const auto entry = song.metadata.find(kMergeDecidedKey);
    if (entry == song.metadata.end()) return std::nullopt;
    auto json = Json::parse(entry->second);
    if (!json.ok() || !json->isObject()) return std::nullopt;
    return std::move(json).take();
}

using Versions = std::set<RevisionId>;

// Ancestors and order of the versions, each asked once.
class History {
public:
    explicit History(const RevisionGraph& graph) : graph_(graph) {}
    // The version itself and everything before it; empty for a version that is not there.
    const Versions& upTo(const RevisionId& version) {
        const auto known = upTo_.find(version);
        if (known != upTo_.end()) return known->second;
        Versions out;
        std::vector<RevisionId> open{version};
        while (!open.empty()) {
            const RevisionId next = open.back();
            open.pop_back();
            const RevisionRecord* node = graph_.node(next);
            if (!node || !out.insert(next).second) continue;
            for (const RevisionId& parent : node->parents) open.push_back(parent);
        }
        return upTo_.emplace(version, std::move(out)).first->second;
    }
    const Versions& upTo(const std::string& version) {
        const auto id = RevisionId::parse(version);
        return id.ok() ? upTo(id.value()) : none_;
    }
    std::optional<RevisionId> newestOf(const Versions& versions) const {
        std::optional<RevisionId> newest;
        std::uint64_t sequence = 0;
        for (const RevisionId& v : versions) {
            const RevisionRecord* node = graph_.node(v);
            if (!node || (newest && node->sequence <= sequence)) continue;
            newest = v;
            sequence = node->sequence;
        }
        return newest;
    }

private:
    const RevisionGraph& graph_;
    std::map<RevisionId, Versions> upTo_;
    const Versions none_{};
};

bool holds(const Versions& versions, const std::string& version) {
    const auto id = RevisionId::parse(version);
    return id.ok() && versions.count(id.value()) > 0;
}

Versions inBoth(const Versions& a, const Versions& b) {
    Versions out;
    std::set_intersection(a.begin(), a.end(), b.begin(), b.end(), std::inserter(out, out.end()));
    return out;
}

void removeAll(Versions& from, const Versions& these) {
    for (const RevisionId& v : these) from.erase(v);
}

// Items with the versions that each side knows for them.
struct Group {
    std::set<std::string> items;
    bool allOthers = false;  // instead of `items`: every item that no record names
    Versions here, there;
};

// A song that lost a record that `version` has (undo, restore) went back to before that merge: for the items of that merge it no longer
// knows the versions after it.
bool forgetAfter(Versions& known, const std::string& into, History& history) {
    Versions after;
    for (const RevisionId& v : known)
        if (v.str() != into && holds(history.upTo(v), into)) after.insert(v);
    removeAll(known, after);
    return !after.empty();
}

bool remembers(const std::vector<KnownRecord>& records, const MergeRecord& record) {
    return std::any_of(records.begin(), records.end(), [&](const KnownRecord& r) { return r.record.sameMerge(record); });
}

}  // namespace

std::vector<MergeRecord> mergeRecords(const Composition& song) {
    std::vector<MergeRecord> out;
    const auto stored = storedIn(song);
    if (!stored || !(*stored)[kRecordsName].isArray()) return out;
    std::int64_t room = kMaxRememberedNumbers;
    for (const Json& entry : (*stored)[kRecordsName].asArray())
        if (auto record = readRecord(entry, room)) out.push_back(std::move(*record));
    return out;
}

void setMergeRecords(Composition& song, const std::vector<MergeRecord>& records) {
    if (records.empty()) {
        song.metadata.erase(kMergeDecidedKey);
        return;
    }
    JsonArray list;
    for (const MergeRecord& record : records) list.push_back(recordJson(record));
    Json out = Json::object();
    out[std::string(kRecordsName)] = Json(std::move(list));
    song.metadata[kMergeDecidedKey] = out.dump();
}

std::map<std::string, std::set<std::string>> keptWithoutRecord(const Composition& song) {
    std::map<std::string, std::set<std::string>> out;
    const auto stored = storedIn(song);
    if (!stored) return out;
    for (const auto& [version, items] : stored->asObject()) {
        if (!RevisionId::parse(version).ok() || !items.isObject()) continue;
        for (const auto& [item, hash] : items.asObject()) out[version].insert(item);
    }
    return out;
}

std::vector<CommonOfItems> commonOfItems(const RevisionGraph& graph, const RevisionId& current, const RevisionId& other,
                                         const std::vector<KnownRecord>& here, const std::vector<KnownRecord>& there,
                                         const std::function<std::vector<KnownRecord>(const RevisionId&)>& recordsOf) {
    History history(graph);
    // What a side knows for an item: its own versions, and those of the other version of each record that names the item.
    const auto known = [&](const RevisionId& version, const std::vector<KnownRecord>& records, const std::string& item) {
        Versions out = history.upTo(version);
        for (const KnownRecord& r : records)
            if (r.has(item)) {
                const Versions& more = history.upTo(r.record.from);
                out.insert(more.begin(), more.end());
            }
        return out;
    };
    std::vector<Group> open;
    std::set<std::string> named;
    {
        std::map<std::vector<bool>, std::set<std::string>> bySignature;  // which records name the item
        for (const auto* side : {&here, &there})
            for (const KnownRecord& r : *side)
                for (const auto& [item, inRecord] : r.items) named.insert(item);
        for (const std::string& item : named) {
            std::vector<bool> signature;
            for (const auto* side : {&here, &there})
                for (const KnownRecord& r : *side) signature.push_back(r.has(item));
            bySignature[signature].insert(item);
        }
        for (const auto& [signature, items] : bySignature)
            open.push_back(Group{items, false, known(current, here, *items.begin()), known(other, there, *items.begin())});
        open.push_back(Group{{}, true, history.upTo(current), history.upTo(other)});
    }
    std::vector<CommonOfItems> out;
    while (!open.empty()) {
        Group group = std::move(open.back());
        open.pop_back();
        const Versions both = inBoth(group.here, group.there);
        const auto common = history.newestOf(both);
        if (!common) continue;
        std::vector<KnownRecord> records = recordsOf(*common);
        // A record of a complete merge says nothing here: the history has it.
        std::erase_if(records, [&](const KnownRecord& r) { return holds(history.upTo(*common), r.record.from); });
        for (const KnownRecord& r : records) {
            Group without{{}, false, group.here, group.there};
            bool changed = false;
            if (!remembers(here, r.record) && !holds(group.here, r.record.from)) changed = forgetAfter(without.here, r.record.into, history);
            if (!remembers(there, r.record) && !holds(group.there, r.record.from)) changed = forgetAfter(without.there, r.record.into, history) || changed;
            if (!changed) continue;
            for (const auto& [item, inRecord] : r.items)
                if (group.allOthers ? named.insert(item).second : group.items.erase(item) > 0) without.items.insert(item);
            if (!without.items.empty()) open.push_back(std::move(without));
        }
        if (group.allOthers || group.items.empty()) continue;  // the common version of the history is right for all others
        std::map<std::vector<bool>, std::set<std::string>> bySignature;
        for (const std::string& item : group.items) {
            std::vector<bool> signature;
            for (const KnownRecord& r : records) signature.push_back(r.has(item));
            bySignature[signature].insert(item);
        }
        for (const auto& [signature, items] : bySignature) {
            CommonOfItems found{items, *common, {}};
            Versions rest = both;
            removeAll(rest, known(*common, records, *items.begin()));
            while (const auto next = history.newestOf(rest)) {
                found.others.push_back(*next);
                removeAll(rest, history.upTo(*next));
            }
            out.push_back(std::move(found));
        }
    }
    return out;
}

}  // namespace mg::ws
