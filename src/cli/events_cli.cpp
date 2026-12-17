// `midigenesis events FILE.mid` and `midigenesis events pair A.mid B.mid`: stable note event ids and their pairing.
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/note_events.h"
#include "midigenesis/midi/song_open.h"

namespace mg::cli {
namespace {
Json eventJson(const midi::NoteEvent& n) {
    return JsonObject{{"id", n.id}, {"track", static_cast<std::int64_t>(n.track)}, {"track_name", n.trackName},
                      {"onset", static_cast<std::int64_t>(n.onset)}, {"end", static_cast<std::int64_t>(n.end)},
                      {"pitch", static_cast<std::int64_t>(n.pitch)}, {"velocity", static_cast<std::int64_t>(n.velocity)},
                      {"channel", static_cast<std::int64_t>(n.channel + 1)}, {"occurrence", static_cast<std::int64_t>(n.occurrence)}};
}
int failWith(int code, const std::string& message) {
    std::cerr << "error: " << message << "\n";
    return code;
}
}  // namespace

int runEvents(const std::vector<std::string>& positional, const std::map<std::string, std::string>& opts) {
    const bool pair = positional.size() == 3 && positional[0] == "pair";
    if (!pair && positional.size() != 1) return failWith(2, "usage: midigenesis events FILE.mid | events pair A.mid B.mid [--tolerance 2]");
    std::vector<std::vector<std::uint8_t>> bytes;
    std::vector<std::vector<midi::NoteEvent>> events;
    for (std::size_t i = pair ? 1 : 0; i < positional.size(); ++i) {
        auto raw = midi::readMidiFile(positional[i]);
        if (!raw) return failWith(3, raw.error().message);
        auto ev = midi::noteEvents(raw.value());
        if (!ev) return failWith(4, "[" + ev.error().code + "] " + ev.error().message);
        bytes.push_back(std::move(raw).take());
        events.push_back(std::move(ev).take());
    }
    if (!pair) {
        JsonArray list;
        for (const auto& n : events[0]) list.push_back(eventJson(n));
        std::cout << Json(JsonObject{{"schema", "mg.events/1"}, {"midi_sha256", sha256Hex(bytes[0])},
                                     {"notes", static_cast<std::int64_t>(list.size())}, {"events", std::move(list)}}).dump(1) << "\n";
        return 0;
    }
    long long tolerance = 2;
    if (auto it = opts.find("tolerance"); it != opts.end()) {
        try {
            std::size_t used = 0;
            tolerance = std::stoll(it->second, &used);
            if (used != it->second.size() || tolerance < 0 || tolerance > 960) throw std::invalid_argument("range");
        } catch (const std::exception&) {
            return failWith(2, "--tolerance needs a whole number of ticks 0..960");
        }
    }
    const auto& a = events[0];
    const auto& b = events[1];
    const auto r = midi::pairEvents(a, b, tolerance);
    JsonArray pairs, ua, ub;
    std::map<std::string, std::int64_t> kinds;
    for (const auto& p : r.pairs) {
        ++kinds[p.kind];
        pairs.push_back(JsonObject{{"a", a[p.a].id}, {"b", b[p.b].id}, {"track_name", b[p.b].trackName}, {"kind", p.kind},
                                   {"velocity_changed", p.velocityChanged}, {"length_changed", p.lengthChanged}});
    }
    for (auto i : r.unresolvedA) ua.push_back(eventJson(a[i]));
    for (auto j : r.unresolvedB) ub.push_back(eventJson(b[j]));
    JsonObject counts;
    for (const auto& [k, n] : kinds) counts[k] = n;
    counts["unresolved_a"] = static_cast<std::int64_t>(ua.size());
    counts["unresolved_b"] = static_cast<std::int64_t>(ub.size());
    std::cout << Json(JsonObject{{"schema", "mg.events.pair/1"}, {"a_sha256", sha256Hex(bytes[0])}, {"b_sha256", sha256Hex(bytes[1])},
                                 {"tolerance", static_cast<std::int64_t>(tolerance)}, {"counts", std::move(counts)},
                                 {"pairs", std::move(pairs)},
                                 {"unresolved", JsonObject{{"a", std::move(ua)}, {"b", std::move(ub)}}}}).dump(1) << "\n";
    return 0;
}
}  // namespace mg::cli
