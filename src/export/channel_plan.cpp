// MG-3582 channel allocation at export. See include/midigenesis/export/channel_plan.h.
#include "midigenesis/export/channel_plan.h"

#include <algorithm>
#include <map>
#include <tuple>
#include <utility>

#include "midigenesis/core/lanes.h"

namespace mg::exporter {

namespace {

constexpr int kMaxPlanPorts = 32;  // 32 lanes never need more than 32 ports

struct Sounding {
    int pitch;
    Tick start;
    Tick end;
};

std::vector<Sounding> soundingNotes(const Track& t) {
    std::vector<Sounding> v;
    v.reserve(t.notes.size());
    for (const auto& n : t.notes) v.push_back({n.pitch, n.start, n.start + std::max<Tick>(n.duration, 1)});
    std::sort(v.begin(), v.end(), [](const Sounding& x, const Sounding& y) {
        return std::tie(x.pitch, x.start, x.end) < std::tie(y.pitch, y.start, y.end);
    });
    return v;
}

std::vector<ControlEvent> sortedControls(const Track& t) {
    std::vector<ControlEvent> v = t.controls;
    std::sort(v.begin(), v.end(), [](const ControlEvent& x, const ControlEvent& y) {
        return std::make_tuple(x.tick, static_cast<int>(x.type), x.a, x.b) <
               std::make_tuple(y.tick, static_cast<int>(y.type), y.a, y.b);
    });
    return v;
}

bool notesClash(const std::vector<Sounding>& a, const std::vector<Sounding>& b) {
    std::size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i].pitch < b[j].pitch) { ++i; continue; }
        if (b[j].pitch < a[i].pitch) { ++j; continue; }
        if (a[i].end <= b[j].start) { ++i; continue; }
        if (b[j].end <= a[i].start) { ++j; continue; }
        return true;  // same key, overlapping sounding times
    }
    return false;
}

bool isDrumLane(const Track& t) {
    return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel;
}

struct Placement {
    std::map<std::pair<int, int>, std::vector<std::size_t>> occupants;  // (port, channel) -> track indices
};

}  // namespace

bool lanesCompatible(const Track& a, const Track& b) {
    if (a.program != b.program) return false;
    if (sortedControls(a) != sortedControls(b)) return false;
    return !notesClash(soundingNotes(a), soundingNotes(b));
}

Result<ChannelPlan> planChannels(const Composition& song, const ChannelPlanOptions& options) {
    if (options.maxPorts < 1)
        return Result<ChannelPlan>::fail("export.channels.invalid", "an export needs at least one port");
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track& t = song.tracks[i];
        if (t.channel < 0 || t.channel > 15)
            return Result<ChannelPlan>::fail("export.channels.invalid",
                                             "track " + laneLabel(song, i) + " has channel " + std::to_string(t.channel + 1) +
                                                 ", outside 1..16");
    }

    ChannelPlan plan;
    plan.routes.resize(song.tracks.size());
    Placement place;
    auto fitsGroup = [&](int port, int channel, std::size_t lane) {
        auto it = place.occupants.find({port, channel});
        if (it == place.occupants.end()) return true;
        for (std::size_t other : it->second)
            if (!lanesCompatible(song.tracks[other], song.tracks[lane])) return false;
        return true;
    };
    auto isFree = [&](int port, int channel) { return place.occupants.find({port, channel}) == place.occupants.end(); };
    auto put = [&](std::size_t lane, int port, int channel, bool replayed) {
        auto& group = place.occupants[{port, channel}];
        LaneRoute& r = plan.routes[lane];
        r.lane = song.tracks[lane].id;
        r.index = lane;
        r.port = port;
        r.channel = channel;
        r.replayed = replayed;
        r.shared = !group.empty();
        if (r.shared)
            plan.shares.push_back(laneLabel(song, group.front()) + " and " + laneLabel(song, lane) + " share port " +
                                  std::to_string(port + 1) + " channel " + std::to_string(channel + 1));
        group.push_back(lane);
        plan.ports = std::max(plan.ports, port + 1);
    };

    std::vector<bool> placed(song.tracks.size(), false);
    if (options.replaySourceRoutes) {
        for (std::size_t i = 0; i < song.tracks.size(); ++i) {
            const Track& t = song.tracks[i];
            // MG-3591 (lead review M2): a lane whose channel the person changed after import is planned like any other lane
            if (t.sourcePort < 0 || t.sourceChannel < 0 || t.channel != t.sourceChannel) continue;
            put(i, t.sourcePort, t.sourceChannel, true);
            placed[i] = true;
        }
    }

    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        if (placed[i]) continue;
        const Track& t = song.tracks[i];
        std::vector<int> candidates;
        if (isDrumLane(t)) {
            candidates.push_back(kPercussionChannel);
        } else {
            for (int ch = 0; ch < 16; ++ch)
                if (ch != kPercussionChannel) candidates.push_back(ch);
        }
        const bool docOk = std::find(candidates.begin(), candidates.end(), t.channel) != candidates.end();
        bool done = false;
        for (int port = 0; port < kMaxPlanPorts && !done; ++port) {
            int chosen = -1;
            if (docOk && isFree(port, t.channel)) chosen = t.channel;
            for (std::size_t k = 0; chosen < 0 && k < candidates.size(); ++k)
                if (isFree(port, candidates[k])) chosen = candidates[k];
            if (chosen < 0 && docOk && fitsGroup(port, t.channel, i)) chosen = t.channel;
            for (std::size_t k = 0; chosen < 0 && k < candidates.size(); ++k)
                if (fitsGroup(port, candidates[k], i)) chosen = candidates[k];
            if (chosen >= 0) {
                put(i, port, chosen, false);
                done = true;
            }
        }
        // Reachable: the song may hold more than 32 lanes (planChannels does not cap the count), so more than 32
        // drum lanes that cannot share channel 10, or lanes that clash with replayed source routes, can fill every
        // port; the plan is then refused rather than written wrong.
        if (!done)
            return Result<ChannelPlan>::fail("export.channels.needs_ports",
                                             "the lanes need more than " + std::to_string(kMaxPlanPorts) + " ports");
    }

    if (plan.ports > options.maxPorts) {
        std::size_t first = 0;
        for (std::size_t i = 0; i < plan.routes.size(); ++i)
            if (plan.routes[i].port >= options.maxPorts) {
                first = i;
                break;
            }
        return Result<ChannelPlan>::fail(
            "export.channels.needs_ports",
            "the lanes need " + std::to_string(plan.ports) + " ports (or files) to keep their sound apart; " +
                std::to_string(options.maxPorts) + (options.maxPorts == 1 ? " is" : " are") +
                " allowed; first lane that did not fit: " + laneLabel(song, first));
    }
    return plan;
}

std::vector<Composition> portSongs(const Composition& song, const ChannelPlan& plan) {
    std::vector<Composition> out;
    for (int port = 0; port < std::max(plan.ports, 1); ++port) {
        Composition c = song;
        c.tracks.clear();
        for (const LaneRoute& r : plan.routes) {
            if (r.port != port || r.index >= song.tracks.size()) continue;
            Track t = song.tracks[r.index];
            t.channel = r.channel;
            c.tracks.push_back(std::move(t));
        }
        out.push_back(std::move(c));
    }
    return out;
}

}  // namespace mg::exporter
