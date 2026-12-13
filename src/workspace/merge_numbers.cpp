// MG-3559: the numbers of tracks and notes in a merge.
#include "midigenesis/workspace/merge_numbers.h"

#include <algorithm>
#include <set>

#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/state.h"

namespace mg::ws {

namespace {

constexpr std::int64_t kLongestRange = 1000000;

const Track* trackOf(const Composition& song, StableId id) {
    for (const Track& t : song.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

std::set<StableId> numbersOf(const Composition& song) {
    std::set<StableId> out;
    for (const Track& t : song.tracks) {
        out.insert(t.id);
        for (const Note& n : t.notes) out.insert(n.id);
    }
    return out;
}

// A list of [from, to, count]. Empty optional: it cannot be read.
std::optional<ItemNumbers> readRanges(const Json& list) {
    if (!list.isArray()) return std::nullopt;
    ItemNumbers out;
    for (const Json& range : list.asArray()) {
        if (!range.isArray() || range.asArray().size() != 3) return std::nullopt;
        const JsonArray& parts = range.asArray();
        for (const Json& part : parts)
            if (!part.isInt() || part.asInt() < 1) return std::nullopt;
        if (parts[2].asInt() > kLongestRange) return std::nullopt;
        for (std::int64_t k = 0; k < parts[2].asInt(); ++k)
            out[static_cast<StableId>(parts[0].asInt() + k)] = static_cast<StableId>(parts[1].asInt() + k);
    }
    return out;
}

Json rangesJson(const ItemNumbers& numbers) {
    JsonArray ranges;
    auto it = numbers.begin();
    while (it != numbers.end()) {
        const auto [from, to] = *it;
        StableId count = 0;
        while (it != numbers.end() && it->first == from + count && it->second == to + count) {
            ++it;
            ++count;
        }
        ranges.push_back(Json(JsonArray{Json(static_cast<std::int64_t>(from)), Json(static_cast<std::int64_t>(to)), Json(static_cast<std::int64_t>(count))}));
    }
    return Json(std::move(ranges));
}

// Gives the metadata entries of tracks their new names. First all are taken out, because two tracks can change places.
void moveTrackEntries(Composition& song, const ItemNumbers& numbers, std::string (*keyOf)(StableId)) {
    std::map<std::string, std::string> moved;
    for (const Track& t : song.tracks) {
        const auto entry = song.metadata.find(keyOf(t.id));
        if (entry == song.metadata.end()) continue;
        moved[keyOf(numberIn(numbers, t.id))] = entry->second;
        song.metadata.erase(entry);
    }
    for (auto& [key, value] : moved) song.metadata[key] = std::move(value);
}

}  // namespace

StableId numberIn(const ItemNumbers& numbers, StableId id) {
    const auto found = numbers.find(id);
    return found == numbers.end() ? id : found->second;
}

RevisionEnvelope withNumbers(RevisionEnvelope version, const ItemNumbers& numbers) {
    if (numbers.empty()) return version;
    Composition& song = version.score;
    moveTrackEntries(song, numbers, previewSoundKey);
    moveTrackEntries(song, numbers, engineRecordKey);
    if (auto locks = regionLocksOf(song); locks.ok() && !locks->empty()) {
        for (RegionLock& lock : locks.value()) {
            for (StableId& track : lock.tracks) track = numberIn(numbers, track);
            std::sort(lock.tracks.begin(), lock.tracks.end());
        }
        (void)setRegionLocks(song, locks.value());
    }
    for (Track& t : song.tracks) {
        t.id = numberIn(numbers, t.id);
        for (Note& n : t.notes) n.id = numberIn(numbers, n.id);
    }
    for (const StableId used : numbersOf(song)) song.nextId = std::max(song.nextId, used + 1);
    version.locks = orch::lockSummaryOf(song);
    return version;
}

RememberedNumbers rememberedNumbers(const Composition& song) {
    RememberedNumbers out;
    const auto stored = song.metadata.find(kMergeNumbersKey);
    if (stored == song.metadata.end()) return out;
    const auto json = Json::parse(stored->second);
    if (!json.ok() || !json->isObject()) return out;
    for (const auto& [version, ranges] : json->asObject())
        if (auto numbers = readRanges(ranges)) out[version] = std::move(*numbers);
    return out;
}

void rememberNumbers(Composition& song, const RememberedNumbers& numbers) {
    if (numbers.empty()) {
        song.metadata.erase(kMergeNumbersKey);
        return;
    }
    Json j = Json::object();
    for (const auto& [version, changed] : numbers) j[version] = rangesJson(changed);
    song.metadata[kMergeNumbersKey] = j.dump();
}

ItemNumbers numbersForMerge(const Composition& base, const Composition& current, const Composition& incoming, const KnownNumbers& known,
                            StableId& next) {
    const std::set<StableId> common = numbersOf(base);
    std::set<StableId> commonHere;                // the numbers that the items of the common version have in the current song
    std::map<StableId, StableId> commonByNumber;  // number in the other version -> number in the common version
    for (const StableId id : common) {
        commonHere.insert(numberIn(known.inCurrent, id));
        commonByNumber[numberIn(known.inIncoming, id)] = id;
    }
    std::map<StableId, const Note*> notesHere;
    std::map<StableId, StableId> trackOfNoteHere;
    for (const Track& t : current.tracks)
        for (const Note& n : t.notes) {
            notesHere[n.id] = &n;
            trackOfNoteHere[n.id] = t.id;
        }

    // New tracks that keep their number: it is free, or the current song has the very same track.
    const auto isNew = [&](StableId id) { return commonByNumber.count(id) == 0; };
    const auto taken = [&](StableId id) { return commonHere.count(id) || notesHere.count(id) || trackOf(current, id); };
    std::set<StableId> sameTracks;
    for (const Track& t : incoming.tracks) {
        const Track* here = trackOf(current, t.id);
        if (isNew(t.id) && !commonHere.count(t.id) && here && *here == t) sameTracks.insert(t.id);
    }
    const auto sameNote = [&](const Note& n, StableId track) {
        if (commonHere.count(n.id) || !notesHere.count(n.id) || !(*notesHere[n.id] == n)) return false;
        const StableId trackHere = isNew(track) ? (sameTracks.count(track) ? track : 0) : numberIn(known.inCurrent, commonByNumber[track]);
        return trackHere != 0 && trackOfNoteHere[n.id] == trackHere;
    };

    std::map<StableId, bool> keepsNumber;  // the new items, ascending by number
    for (const Track& t : incoming.tracks) {
        if (isNew(t.id)) keepsNumber[t.id] = !taken(t.id) || sameTracks.count(t.id);
        for (const Note& n : t.notes)
            if (isNew(n.id)) keepsNumber[n.id] = !taken(n.id) || sameNote(n, t.id);
    }
    ItemNumbers out;
    for (const auto& [there, inBase] : commonByNumber) {
        const StableId here = numberIn(known.inCurrent, inBase);
        if (there != here) out[there] = here;
    }
    for (const auto& [id, keeps] : keepsNumber)
        if (!keeps) out[id] = next++;
    return out;
}

void separateChannels(const Composition& base, const Composition& current, Composition& incoming) {
    std::set<int> addedHere, used;
    for (const Track& t : current.tracks) {
        used.insert(t.channel);
        if (!trackOf(base, t.id)) addedHere.insert(t.channel);
    }
    for (const Track& t : incoming.tracks) used.insert(t.channel);
    for (Track& t : incoming.tracks) {
        if (trackOf(base, t.id) || trackOf(current, t.id)) continue;
        if (t.channel == kPercussionChannel || !addedHere.count(t.channel)) continue;
        for (int channel = 0; channel < 16; ++channel) {
            if (channel == kPercussionChannel || used.count(channel)) continue;
            t.channel = channel;
            used.insert(channel);
            break;
        }
    }
}

RememberedNumbers numbersAfterMerge(const Composition& current, const Composition& incoming, const ItemNumbers& numbers,
                                    const std::string& incomingVersion) {
    RememberedNumbers out = rememberedNumbers(current);
    for (const auto& [version, there] : rememberedNumbers(incoming)) {
        if (out.count(version)) continue;
        // From that version to the other one, and from there to the merged song. A number that is the same in the first two can be
        // another one here.
        ItemNumbers both;
        std::set<StableId> newThere;
        for (const auto& [from, to] : there) {
            newThere.insert(to);
            if (numberIn(numbers, to) != from) both[from] = numberIn(numbers, to);
        }
        for (const auto& [from, to] : numbers)
            if (!there.count(from) && !newThere.count(from)) both[from] = to;
        out[version] = std::move(both);
    }
    if (!numbers.empty() && !incomingVersion.empty()) out[incomingVersion] = numbers;
    return out;
}

}  // namespace mg::ws
