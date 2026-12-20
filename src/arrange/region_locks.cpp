// MG-443 person-facing region lock operations (see include/midigenesis/arrange/region_locks.h). Qt-free.
#include "midigenesis/arrange/region_locks.h"

#include <algorithm>
#include <sstream>

namespace mg::arrange {

std::string_view regionScopeName(RegionScope s) {
    switch (s) {
        case RegionScope::Section: return "section";
        case RegionScope::Track: return "track";
        case RegionScope::Chord: return "chord";
        case RegionScope::Note: return "note";
        case RegionScope::Range: return "range";
    }
    return "range";
}

std::string nextRegionLockId(const std::vector<RegionLock>& locks) {
    unsigned long best = 0;
    for (const auto& l : locks) best = std::max(best, std::stoul(l.id.substr(2)));
    return "rl" + std::to_string(best + 1);
}

Result<RegionLock> regionLockFor(const Composition& c, const RegionLockRequest& r) {
    using R = Result<RegionLock>;
    auto existing = regionLocksOf(c);
    if (!existing.ok()) return existing.error();
    RegionLock l;
    l.id = nextRegionLockId(existing.value());
    l.reason = r.reason;
    l.scope = std::string(regionScopeName(r.scope));
    int b0 = r.startBar, b1 = r.endBar;
    if (r.scope == RegionScope::Section) {
        if (r.section >= c.sections.size()) return R::fail("region.bad_section", "no such section");
        b0 = c.sections[r.section].startBar;
        b1 = b0 + c.sections[r.section].bars;
    }
    if (b0 < 0 || b1 <= b0 || b1 > 100000) return R::fail("region.bad_range", "choose a bar range with at least one bar");
    l.start = c.timeMap.barToTick(b0);
    l.end = c.timeMap.barToTick(b1);
    std::vector<StableId> tracks = r.tracks;
    std::sort(tracks.begin(), tracks.end());
    tracks.erase(std::unique(tracks.begin(), tracks.end()), tracks.end());
    for (auto id : tracks) {
        bool found = false;
        for (const auto& t : c.tracks) found = found || t.id == id;
        if (!found) return R::fail("region.bad_tracks", "track " + std::to_string(id) + " does not exist");
    }
    switch (r.scope) {
        case RegionScope::Section: l.kinds = kRegionAllKinds; break;
        case RegionScope::Track:
            if (tracks.empty()) return R::fail("region.bad_tracks", "choose at least one track");
            l.tracks = tracks;
            l.kinds = kRegionAllKinds;
            break;
        case RegionScope::Chord: l.kinds = kRegionChords; break;
        case RegionScope::Note:
            if (tracks.empty()) return R::fail("region.bad_tracks", "choose at least one track");
            l.tracks = tracks;
            l.kinds = kRegionNotes;
            break;
        case RegionScope::Range:
            l.tracks = tracks;
            l.kinds = kRegionAllKinds;
            break;
    }
    if (r.aspect != "all") {  // MG-1559
        if (r.scope == RegionScope::Chord) return R::fail("region.bad_aspect", "time and edit locks protect notes, not chords");
        l.aspect = r.aspect;
        l.kinds = kRegionNotes;
    }
    if (auto v = validateRegionLock(l); !v.ok()) return v.error();
    return l;
}

Status addRegionLock(Composition& c, const RegionLockRequest& r) {
    auto l = regionLockFor(c, r);
    if (!l.ok()) return l.error();
    auto locks = regionLocksOf(c).take();
    locks.push_back(std::move(l).take());
    return setRegionLocks(c, std::move(locks));
}

Status removeRegionLock(Composition& c, std::string_view id) {
    auto locks = regionLocksOf(c);
    if (!locks.ok()) {
        if (id == "malformed") {
            c.metadata.erase(kRegionLocksKey);
            return okStatus();
        }
        return locks.error();
    }
    auto v = locks.value();
    auto it = std::find_if(v.begin(), v.end(), [&](const RegionLock& l) { return l.id == id; });
    if (it == v.end()) return Status::fail("region.unknown", "no region lock '" + std::string(id) + "'");
    v.erase(it);
    return setRegionLocks(c, std::move(v));
}

std::string regionLockText(const Composition& c, const RegionLock& l) {
    std::ostringstream os;
    const auto a = c.timeMap.positionAt(l.start);
    const auto b = c.timeMap.positionAt(l.end - 1);
    auto bb = [](const MusicalPosition& p) { return std::to_string(p.bar + 1) + "." + std::to_string(p.beat + 1); };
    os << l.id << ": bars " << bb(a) << "-" << bb(b) << " (ticks " << l.start << "-" << l.end << "), ";
    if (l.tracks.empty()) {
        os << "all tracks";
    } else {
        os << "tracks ";
        for (std::size_t i = 0; i < l.tracks.size(); ++i) {
            std::string name = "track " + std::to_string(l.tracks[i]) + " (missing)";
            for (const auto& t : c.tracks)
                if (t.id == l.tracks[i]) name = t.name;
            os << (i ? ", " : "") << name;
        }
    }
    if (l.aspect == "time") os << ", time lock: protects note start and length";  // MG-1559
    else if (l.aspect == "edit") os << ", edit lock: protects note pitch, velocity, articulation and motif";
    else os << ", protects " << regionKindsText(l.kinds);
    os << " - reason: " << l.reason;
    return os.str();
}

std::string explainViolations(const Composition& before, const std::vector<std::string>& violations) {
    auto locks = regionLocksOf(before);
    std::ostringstream os;
    for (std::size_t i = 0; i < violations.size(); ++i) {
        const auto& v = violations[i];
        if (i) os << "\n";
        if (v == "region:malformed") {
            os << "The stored region locks cannot be read, so every change is refused until you repair or remove them.";
            continue;
        }
        if (v.rfind("region:", 0) == 0 && locks.ok()) {
            const std::string id = v.substr(7);
            bool found = false;
            for (const auto& l : locks.value())
                if (l.id == id) {
                    os << "Locked region " << regionLockText(before, l);
                    found = true;
                }
            if (found) continue;
        }
        os << "Locked: " << v;
    }
    return os.str();
}

}  // namespace mg::arrange
