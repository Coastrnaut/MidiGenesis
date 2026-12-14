// Lanes: tracks by their identity (MG-3580..3584).
#include "midigenesis/core/lanes.h"

#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

namespace mg {

namespace {

std::size_t countName(const Composition& c, const std::string& name) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.name == name ? 1 : 0;
    return n;
}

// "id:<n>": digits only, no sign, no leading zero, within 64 bits.
std::optional<StableId> idReference(std::string_view ref) {
    constexpr std::string_view prefix = "id:";
    if (ref.substr(0, prefix.size()) != prefix) return std::nullopt;
    const std::string_view digits = ref.substr(prefix.size());
    if (digits.empty() || (digits.size() > 1 && digits[0] == '0')) return std::nullopt;
    StableId v = 0;
    for (const char ch : digits) {
        if (ch < '0' || ch > '9') return std::nullopt;
        const auto d = static_cast<StableId>(ch - '0');
        if (v > (std::numeric_limits<StableId>::max() - d) / 10) return std::nullopt;
        v = v * 10 + d;
    }
    return v;
}

}  // namespace

bool laneIdUsable(const Composition& c, std::size_t index) {
    const StableId id = c.tracks[index].id;
    if (id == 0) return false;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (i != index && c.tracks[i].id == id) return false;
    return true;
}

std::string laneLabel(const Composition& c, std::size_t index) {
    const Track& t = c.tracks[index];
    std::string out = "'" + t.name + "'";
    if (t.name.empty() || countName(c, t.name) > 1) out += " (id " + std::to_string(t.id) + ")";
    return out;
}

Result<std::size_t> findLane(const Composition& c, std::string_view ref) {
    std::vector<std::size_t> byName;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].name == ref) byName.push_back(i);
    if (byName.size() == 1) return byName.front();
    if (byName.size() > 1) {
        std::string list;
        for (std::size_t k = 0; k < byName.size(); ++k) {
            if (k > 0) list += ", ";
            list += "'" + c.tracks[byName[k]].name + "' (id " + std::to_string(c.tracks[byName[k]].id) + ")";
        }
        return Error{"lane.ambiguous", std::to_string(byName.size()) + " tracks are named '" + std::string(ref) + "': " + list + "; name it as id:<n>"};
    }
    if (const auto id = idReference(ref)) {
        std::vector<std::size_t> byId;
        for (std::size_t i = 0; i < c.tracks.size(); ++i)
            if (c.tracks[i].id == *id) byId.push_back(i);
        if (byId.size() == 1 && *id != 0) return byId.front();
        if (byId.size() > 1)
            return Error{"lane.unknown", "the ID " + std::to_string(*id) + " is held by more than one track, so it names none of them"};
        return Error{"lane.unknown", "no track has the ID " + std::to_string(*id)};
    }
    return Error{"lane.unknown", "no track is named '" + std::string(ref) + "'"};
}

Result<std::vector<StableId>> declareLanes(Composition& c, const std::vector<LaneSpec>& lanes) {
    if (lanes.size() > kMaxLanes)
        return Error{"lane.too_many", "a lane layout holds at most " + std::to_string(kMaxLanes) + " lanes; this one has " + std::to_string(lanes.size())};
    for (std::size_t k = 0; k < lanes.size(); ++k)
        if (lanes[k].program < 0 || lanes[k].program > 127)
            return Error{"lane.invalid", "lane " + std::to_string(k + 1) + " '" + lanes[k].name + "': instrument " + std::to_string(lanes[k].program + 1) +
                                             " is outside 1..128"};
    auto isDrum = [](TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; };
    std::size_t melodic = 0;
    for (const auto& t : c.tracks) melodic += isDrum(t.role) ? 0 : 1;
    std::vector<StableId> ids;
    ids.reserve(lanes.size());
    for (const auto& spec : lanes) {
        Track t;
        t.id = c.allocateId();
        t.name = spec.name;
        t.role = spec.role;
        t.program = spec.program;
        if (isDrum(spec.role)) t.channel = kPercussionChannel;
        else {
            const int slot = static_cast<int>(melodic++ % 15);  // 0..14 -> channels 0..15 without 9
            t.channel = slot < kPercussionChannel ? slot : slot + 1;
        }
        ids.push_back(t.id);
        c.tracks.push_back(std::move(t));
    }
    return ids;
}

Result<std::size_t> setLaneLock(Composition& c, std::string_view ref, bool locked) {
    auto at = findLane(c, ref);
    if (!at.ok()) return at;
    c.tracks[at.value()].locked = locked;
    return at;
}

}  // namespace mg
