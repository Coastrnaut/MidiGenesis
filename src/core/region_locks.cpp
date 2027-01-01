// MG-443 region locks (see include/midigenesis/core/region_locks.h). Qt-free.
#include "midigenesis/core/region_locks.h"

#include <algorithm>
#include <limits>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg {

namespace {

bool validId(const std::string& id) {
    if (id.size() < 3 || id.size() > 8 || id.compare(0, 2, "rl") != 0) return false;
    if (id[2] == '0') return false;
    for (std::size_t i = 2; i < id.size(); ++i)
        if (id[i] < '0' || id[i] > '9') return false;
    return true;
}

const char* const kScopes[] = {"section", "track", "chord", "note", "range"};

Json lockToJson(const RegionLock& l) {
    Json j = Json::object();
    j["id"] = l.id;
    j["start"] = static_cast<std::int64_t>(l.start);
    j["end"] = static_cast<std::int64_t>(l.end);
    Json tr = Json::array();
    for (auto t : l.tracks) tr.push(Json(static_cast<std::int64_t>(t)));
    j["tracks"] = tr;
    Json k = Json::array();  // sorted names
    if (l.kinds & kRegionChords) k.push(Json("chords"));
    if (l.kinds & kRegionControls) k.push(Json("controls"));
    if (l.kinds & kRegionNotes) k.push(Json("notes"));
    j["kinds"] = k;
    j["reason"] = l.reason;
    j["scope"] = l.scope;
    if (l.aspect != "all") j["aspect"] = l.aspect;  // MG-1559: absent for full locks (MG-443 bytes kept)
    return j;
}

Result<RegionLock> lockFromJson(const Json& j) {
    using R = Result<RegionLock>;
    if (!j.isObject()) return R::fail("region.malformed", "a region lock must be an object");
    for (const char* k : {"id", "start", "end", "tracks", "kinds", "reason", "scope"})
        if (!j.contains(k)) return R::fail("region.malformed", std::string("a region lock lacks '") + k + "'");
    const bool hasAspect = j.contains("aspect");  // MG-1559
    if (j.asObject().size() != (hasAspect ? 8u : 7u)) return R::fail("region.malformed", "a region lock has unknown fields");
    if (hasAspect && !j["aspect"].isString()) return R::fail("region.malformed", "a region lock field has the wrong type");
    RegionLock l;
    if (!j["id"].isString() || !j["start"].isInt() || !j["end"].isInt() || !j["tracks"].isArray() || !j["kinds"].isArray() ||
        !j["reason"].isString() || !j["scope"].isString())
        return R::fail("region.malformed", "a region lock field has the wrong type");
    l.id = j["id"].asString();
    l.start = j["start"].asInt();
    l.end = j["end"].asInt();
    for (const auto& t : j["tracks"].asArray()) {
        if (!t.isInt() || t.asInt() <= 0) return R::fail("region.malformed", "track ids must be positive integers");
        l.tracks.push_back(static_cast<StableId>(t.asInt()));
    }
    l.kinds = 0;
    for (const auto& k : j["kinds"].asArray()) {
        const std::string s = k.asString();
        if (s == "notes") l.kinds |= kRegionNotes;
        else if (s == "controls") l.kinds |= kRegionControls;
        else if (s == "chords") l.kinds |= kRegionChords;
        else return R::fail("region.malformed", "unknown kind '" + s + "'");
    }
    l.reason = j["reason"].asString();
    l.scope = j["scope"].asString();
    if (hasAspect) {
        l.aspect = j["aspect"].asString();
        if (l.aspect == "all") return R::fail("region.malformed", "a full region lock is stored without 'aspect'");
    }
    if (auto v = validateRegionLock(l); !v.ok()) return R::fail("region.malformed", v.error().message);
    return l;
}

Tick soundEnd(Tick start, Tick duration) { return start + std::max<Tick>(duration, 1); }
bool overlaps(Tick s, Tick e, const RegionLock& l) { return s < l.end && e > l.start; }

// Per-item lock flags are excluded: locking or unlocking a single item inside a region is not a material change.
using NoteKey = std::tuple<StableId, StableId, Tick, Tick, int, int, int, std::string>;  // track, id, start, duration, pitch, velocity, articulation, motif
using CtlKey = std::tuple<StableId, Tick, int, int, int>;
using ChordKey = std::string;

std::multiset<NoteKey> protectedNotes(const Composition& c, const RegionLock& l) {
    std::multiset<NoteKey> out;
    for (const auto& t : c.tracks) {
        if (!regionLockCovers(l, t.id)) continue;
        for (const auto& n : t.notes)
            if (overlaps(n.start, soundEnd(n.start, n.duration), l))
                out.insert({t.id, n.id, n.start, n.duration, n.pitch, n.velocity, static_cast<int>(n.articulation), n.motifId});
    }
    return out;
}

// MG-1559 time lock: when and how long the protected notes sound.
using TimeKey = std::tuple<StableId, StableId, Tick, Tick>;  // track, id, start, duration
std::multiset<TimeKey> protectedTiming(const Composition& c, const RegionLock& l) {
    std::multiset<TimeKey> out;
    for (const auto& t : c.tracks) {
        if (!regionLockCovers(l, t.id)) continue;
        for (const auto& n : t.notes)
            if (overlaps(n.start, soundEnd(n.start, n.duration), l)) out.insert({t.id, n.id, n.start, n.duration});
    }
    return out;
}

// MG-1559 edit lock: the content of every note that sounds in the range before or after the change, matched by id, so a
// moved note (also one moved out of or into the range) is the same note.
bool protectedContentChanged(const Composition& before, const Composition& after, const RegionLock& l) {
    using Content = std::tuple<StableId, int, int, int, std::string>;  // track, pitch, velocity, articulation, motif
    auto index = [&](const Composition& c, std::map<StableId, Content>& all, std::set<StableId>& inRange) {
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) {
                all[n.id] = {t.id, n.pitch, n.velocity, static_cast<int>(n.articulation), n.motifId};
                if (regionLockCovers(l, t.id) && overlaps(n.start, soundEnd(n.start, n.duration), l)) inRange.insert(n.id);
            }
    };
    std::map<StableId, Content> a, b;
    std::set<StableId> ids;
    index(before, a, ids);
    index(after, b, ids);
    for (StableId id : ids) {
        const auto ia = a.find(id), ib = b.find(id);
        if (ia == a.end() || ib == b.end() || ia->second != ib->second) return true;  // added, removed or edited
    }
    return false;
}

std::multiset<CtlKey> protectedControls(const Composition& c, const RegionLock& l) {
    std::multiset<CtlKey> out;
    for (const auto& t : c.tracks) {
        if (!regionLockCovers(l, t.id)) continue;
        for (const auto& e : t.controls)
            if (e.tick >= l.start && e.tick < l.end) out.insert({t.id, e.tick, static_cast<int>(e.type), e.a, e.b});
    }
    return out;
}

std::multiset<ChordKey> protectedChords(const Composition& c, const RegionLock& l) {
    std::multiset<ChordKey> out;
    for (const auto& ch : c.chords)
        if (overlaps(ch.start, soundEnd(ch.start, ch.duration), l)) {
            Json j = Json::object();
            j["s"] = static_cast<std::int64_t>(ch.start);
            j["d"] = static_cast<std::int64_t>(ch.duration);
            j["sym"] = ch.symbol;
            j["rn"] = ch.roman;
            j["root"] = ch.root;
            Json pcs = Json::array();
            for (int p : ch.pitchClasses) pcs.push(Json(p));
            j["pcs"] = pcs;
            j["bass"] = ch.bass;
            out.insert(j.dump());
        }
    return out;
}

bool exempted(const std::vector<std::string>& exempt, const std::string& key) {
    return std::find(exempt.begin(), exempt.end(), "region:" + key) != exempt.end();
}

}  // namespace

Status validateRegionLock(const RegionLock& l) {
    if (!validId(l.id)) return Status::fail("region.bad_id", "region lock ids are 'rl' followed by 1..999999");
    if (l.start < 0 || l.end <= l.start || l.end > kMaxRegionLockTick)
        return Status::fail("region.bad_range", "a region lock needs 0 <= start < end <= 2^40 ticks");
    for (std::size_t i = 0; i < l.tracks.size(); ++i)
        if (l.tracks[i] == 0 || (i > 0 && l.tracks[i] <= l.tracks[i - 1]))
            return Status::fail("region.bad_tracks", "track ids must be positive, ascending and unique");
    if (l.kinds == 0 || (l.kinds & ~kRegionAllKinds) != 0)
        return Status::fail("region.bad_kinds", "a region lock protects at least one of notes, controller events and chords");
    if (l.reason.empty() || l.reason.size() > kMaxRegionLockReason)
        return Status::fail("region.bad_reason", "a reason is required (1 to 200 characters)");
    for (unsigned char ch : l.reason)
        if (ch < 0x20 || ch == 0x7f) return Status::fail("region.bad_reason", "the reason must not contain control characters");
    if (std::find(std::begin(kScopes), std::end(kScopes), l.scope) == std::end(kScopes))
        return Status::fail("region.bad_scope", "scope must be section, track, chord, note or range");
    if (l.aspect != "all" && l.aspect != "time" && l.aspect != "edit")
        return Status::fail("region.bad_aspect", "a region lock protects everything, time or edits");
    if (l.aspect != "all" && l.kinds != kRegionNotes)
        return Status::fail("region.bad_aspect", "time and edit locks protect notes only");
    return okStatus();
}

Result<std::vector<RegionLock>> regionLocksOf(const Composition& c) {
    using R = Result<std::vector<RegionLock>>;
    auto it = c.metadata.find(kRegionLocksKey);
    if (it == c.metadata.end()) return std::vector<RegionLock>{};
    auto j = Json::parse(it->second);
    if (!j.ok() || !j->isArray()) return R::fail("region.malformed", "the stored region locks cannot be read");
    std::vector<RegionLock> out;
    std::set<std::string> ids;
    for (const auto& x : j->asArray()) {
        auto l = lockFromJson(x);
        if (!l.ok()) return l.error();
        if (!ids.insert(l->id).second) return R::fail("region.malformed", "duplicate region lock id " + l->id);
        out.push_back(std::move(l).take());
    }
    if (out.empty() || out.size() > kMaxRegionLocks) return R::fail("region.malformed", "the stored region lock list has an invalid size");
    return out;
}

Status setRegionLocks(Composition& c, std::vector<RegionLock> locks) {
    if (locks.size() > kMaxRegionLocks) return Status::fail("region.too_many", "at most 256 region locks per song");
    std::set<std::string> ids;
    for (const auto& l : locks) {
        if (auto v = validateRegionLock(l); !v.ok()) return v;
        if (!ids.insert(l.id).second) return Status::fail("region.duplicate", "duplicate region lock id " + l.id);
    }
    if (locks.empty()) {
        c.metadata.erase(kRegionLocksKey);
        return okStatus();
    }
    std::sort(locks.begin(), locks.end(), [](const RegionLock& a, const RegionLock& b) {
        return std::stoul(a.id.substr(2)) < std::stoul(b.id.substr(2));
    });
    Json arr = Json::array();
    for (const auto& l : locks) arr.push(lockToJson(l));
    c.metadata[kRegionLocksKey] = arr.dump();
    return okStatus();
}

std::string regionLockJson(const RegionLock& l) { return lockToJson(l).dump(); }
std::string regionLockDigest(const RegionLock& l) { return sha256Hex(regionLockJson(l)).substr(0, 16); }

bool regionLockCovers(const RegionLock& l, StableId trackId) {
    return l.tracks.empty() || std::binary_search(l.tracks.begin(), l.tracks.end(), trackId);
}

std::string regionKindsText(std::uint8_t kinds) {
    std::string out;
    if (kinds & kRegionNotes) out += "notes";
    if (kinds & kRegionControls) out += std::string(out.empty() ? "" : ", ") + "controller events";
    if (kinds & kRegionChords) out += std::string(out.empty() ? "" : ", ") + "chords";
    return out;
}

std::vector<std::string> regionLockSummaryKeys(const Composition& c) {
    auto it = c.metadata.find(kRegionLocksKey);
    if (it == c.metadata.end()) return {};
    auto locks = regionLocksOf(c);
    if (!locks.ok()) return {"malformed#" + sha256Hex(it->second).substr(0, 16)};
    std::vector<std::string> out;
    for (const auto& l : locks.value()) out.push_back(l.id + "#" + regionLockDigest(l));
    return out;
}

std::vector<std::string> regionLockViolations(const Composition& before, const Composition& after, const std::vector<std::string>& exempt) {
    std::vector<std::string> out;
    auto it = before.metadata.find(kRegionLocksKey);
    if (it == before.metadata.end()) return out;
    auto locks = regionLocksOf(before);
    if (!locks.ok()) {
        const std::string key = "malformed#" + sha256Hex(it->second).substr(0, 16);
        if (exempted(exempt, key)) return out;
        // Fail closed: only the stored lock value itself may change.
        Composition a = before, b = after;
        a.metadata.erase(kRegionLocksKey);
        b.metadata.erase(kRegionLocksKey);
        if (toJson(a).dump() != toJson(b).dump()) out.push_back("region:malformed");
        return out;
    }
    for (const auto& l : locks.value()) {
        if (exempted(exempt, l.id + "#" + regionLockDigest(l))) continue;
        if (regionMaterialChanged(before, after, l)) out.push_back("region:" + l.id);
    }
    return out;
}

bool regionMaterialChanged(const Composition& before, const Composition& after, const RegionLock& l) {
    if (l.end <= l.start) return false;
    if (l.aspect == "time") return protectedTiming(before, l) != protectedTiming(after, l);  // MG-1559
    if (l.aspect == "edit") return protectedContentChanged(before, after, l);
    return ((l.kinds & kRegionNotes) && protectedNotes(before, l) != protectedNotes(after, l)) ||
           ((l.kinds & kRegionControls) && protectedControls(before, l) != protectedControls(after, l)) ||
           ((l.kinds & kRegionChords) && protectedChords(before, l) != protectedChords(after, l));
}

std::vector<RegionLock> lockedSectionRegions(const Composition& c) {
    std::vector<RegionLock> out;
    for (const auto& sec : c.sections) {
        if (!sec.locked || sec.startBar < 0 || sec.bars <= 0 || sec.startBar > std::numeric_limits<int>::max() - sec.bars) continue;
        RegionLock l;
        l.id = "section";
        l.start = c.timeMap.barToTick(sec.startBar);
        l.end = c.timeMap.barToTick(sec.startBar + sec.bars);
        l.kinds = kRegionAllKinds;
        l.reason = sec.label;
        l.scope = "section";
        if (l.end > l.start) out.push_back(std::move(l));
    }
    return out;
}

bool noteSoundsIn(const Note& n, const RegionLock& l) { return l.end > l.start && overlaps(n.start, soundEnd(n.start, n.duration), l); }

namespace {
// MG-829: " (track <n> of <total>)" for a track violation key "<name>" (unique name) or "<name>#<n>" (shared name).
std::string trackPosition(const Composition& c, const std::string& key) {
    const std::string total = std::to_string(c.tracks.size());
    std::size_t hits = 0, at = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].name == key) {
            ++hits;
            at = i;
        }
    if (hits == 1) return " (track " + std::to_string(at + 1) + " of " + total + ")";
    const auto hash = key.rfind('#');
    if (hash == std::string::npos || hash + 1 >= key.size()) return {};
    std::size_t pos = 0;
    for (std::size_t i = hash + 1; i < key.size(); ++i) {
        if (key[i] < '0' || key[i] > '9' || pos > c.tracks.size()) return {};
        pos = pos * 10 + static_cast<std::size_t>(key[i] - '0');
    }
    if (pos == 0 || pos > c.tracks.size() || c.tracks[pos - 1].name != key.substr(0, hash)) return {};
    return " (track " + std::to_string(pos) + " of " + total + ")";
}
}  // namespace

std::string regionAspectText(const RegionLock& l) {
    return l.aspect == "time" ? "time lock" : l.aspect == "edit" ? "edit lock" : std::string();
}

std::string regionLocksWayOut(std::string_view then) {
    return "Remove them in the Region locks panel, or go back to a version whose locks can be read, then " + std::string(then);
}

std::string describeLockViolations(const Composition& before, const std::vector<std::string>& violations) {
    auto locks = regionLocksOf(before);
    std::string out;
    for (const auto& v : violations) {
        if (!out.empty()) out += ", ";
        out += v;
        if (v.rfind("track:", 0) == 0) out += trackPosition(before, v.substr(6));  // MG-829
        if (v.rfind("region:", 0) == 0 && locks.ok())
            for (const auto& l : locks.value())
                if ("region:" + l.id == v.substr(0, v.find('#')))  // a changed lock is named id#digest (MG-4841)
                    out += " (" + (l.aspect == "all" ? std::string() : regionAspectText(l) + "; ") + "reason: " + l.reason + ")";
    }
    return out;
}

}  // namespace mg
