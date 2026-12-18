#include "midigenesis/midi/note_events.h"

#include <algorithm>
#include <deque>
#include <map>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::midi {

std::string noteEventId(const std::string& trackName, Tick onset, int pitch, int occurrence) {
    const std::string key = trackName + '\x1f' + std::to_string(onset) + '\x1f' + std::to_string(pitch) + '\x1f' +
                            std::to_string(occurrence);
    return sha256Hex(key).substr(0, 16);
}

Result<std::vector<NoteEvent>> noteEvents(const std::vector<std::uint8_t>& bytes) {
    auto smf = readSmf(bytes);
    if (!smf) return smf.error();
    std::vector<NoteEvent> out;
    for (std::size_t ti = 0; ti < smf->tracks.size(); ++ti) {
        const auto& events = smf->tracks[ti].events;
        std::string name;
        bool named = false;
        Tick last = 0;
        for (const auto& e : events) {
            last = std::max(last, e.tick);
            if (!named && e.isMeta() && e.metaType == 0x03) {
                name.assign(e.data.begin(), e.data.end());
                named = true;
            }
        }
        const std::size_t first = out.size();
        std::map<std::pair<int, int>, std::deque<std::size_t>> open;  // (channel, pitch) -> open notes, oldest first
        std::map<std::pair<int, int>, int> cc;  // (channel, controller 7 or 11) -> value in effect (MG-3678)
        for (const auto& e : events) {
            if (e.isMeta() || e.isSysEx() || e.data.size() < 2) continue;
            const int kind = e.kind(), ch = e.channel(), key = e.data[0], vel = e.data[1];
            if (kind == 0xB0 && (key == 7 || key == 11)) cc[{ch, key}] = vel;
            if (kind == 0x90 && vel > 0) {
                NoteEvent n;
                n.track = static_cast<int>(ti);
                n.onset = e.tick;
                n.end = -1;
                n.pitch = key;
                n.velocity = vel;
                n.channel = ch;
                if (auto c = cc.find({ch, 7}); c != cc.end()) n.cc7 = c->second;
                if (auto c = cc.find({ch, 11}); c != cc.end()) n.cc11 = c->second;
                open[{ch, key}].push_back(out.size());
                out.push_back(std::move(n));
            } else if (kind == 0x80 || (kind == 0x90 && vel == 0)) {
                auto& q = open[{ch, key}];
                if (!q.empty()) {
                    out[q.front()].end = e.tick;
                    q.pop_front();
                }
            }
        }
        std::map<std::tuple<Tick, int>, int> seen;
        for (std::size_t i = first; i < out.size(); ++i) {
            auto& n = out[i];
            if (n.end < 0) n.end = last;
            n.trackName = name;
            n.occurrence = seen[{n.onset, n.pitch}]++;
            n.id = noteEventId(name, n.onset, n.pitch, n.occurrence);
        }
    }
    return out;
}

EventPairing pairEvents(const std::vector<NoteEvent>& a, const std::vector<NoteEvent>& b, Tick tolerance) {
    EventPairing r;
    std::vector<bool> usedA(a.size()), usedB(b.size());
    auto add = [&](std::size_t i, std::size_t j, const char* kind) {
        usedA[i] = usedB[j] = true;
        r.pairs.push_back({i, j, kind, a[i].velocity != b[j].velocity, a[i].end - a[i].onset != b[j].end - b[j].onset});
    };
    std::map<std::pair<std::string, std::string>, std::size_t> ids;  // (track name, id) -> index in a
    for (std::size_t i = 0; i < a.size(); ++i) ids.emplace(std::make_pair(a[i].trackName, a[i].id), i);
    for (std::size_t j = 0; j < b.size(); ++j)
        if (auto it = ids.find({b[j].trackName, b[j].id}); it != ids.end() && !usedA[it->second]) add(it->second, j, "exact");
    // A register move: the one note left on each side with the same onset and pitch class (chords moved by octaves).
    {
        std::map<std::tuple<std::string, Tick, int>, std::vector<std::size_t>> pcA, pcB;
        for (std::size_t i = 0; i < a.size(); ++i) if (!usedA[i]) pcA[{a[i].trackName, a[i].onset, a[i].pitch % 12}].push_back(i);
        for (std::size_t j = 0; j < b.size(); ++j) if (!usedB[j]) pcB[{b[j].trackName, b[j].onset, b[j].pitch % 12}].push_back(j);
        for (const auto& [k, js] : pcB)
            if (auto it = pcA.find(k); it != pcA.end() && it->second.size() == 1 && js.size() == 1) add(it->second[0], js[0], "register");
    }
    // The one note left on each side at the same onset: any other pitch change.
    std::map<std::pair<std::string, Tick>, std::vector<std::size_t>> atA, atB;
    for (std::size_t i = 0; i < a.size(); ++i) if (!usedA[i]) atA[{a[i].trackName, a[i].onset}].push_back(i);
    for (std::size_t j = 0; j < b.size(); ++j) if (!usedB[j]) atB[{b[j].trackName, b[j].onset}].push_back(j);
    for (const auto& [k, js] : atB)
        if (auto it = atA.find(k); it != atA.end() && it->second.size() == 1 && js.size() == 1) add(it->second[0], js[0], "pitch");
    // Same pitch, onset moved by 1..tolerance ticks, unique both ways.
    auto near = [&](const NoteEvent& x, const NoteEvent& y) {
        const Tick d = x.onset > y.onset ? x.onset - y.onset : y.onset - x.onset;
        return x.trackName == y.trackName && x.pitch == y.pitch && d > 0 && d <= tolerance;
    };
    for (std::size_t j = 0; j < b.size(); ++j) {
        if (usedB[j]) continue;
        std::vector<std::size_t> cand;
        for (std::size_t i = 0; i < a.size(); ++i) if (!usedA[i] && near(a[i], b[j])) cand.push_back(i);
        if (cand.size() != 1) continue;
        std::size_t back = 0;
        for (std::size_t k = 0; k < b.size(); ++k) if (!usedB[k] && near(a[cand[0]], b[k])) ++back;
        if (back == 1) add(cand[0], j, "onset");
    }
    for (std::size_t i = 0; i < a.size(); ++i) if (!usedA[i]) r.unresolvedA.push_back(i);
    for (std::size_t j = 0; j < b.size(); ++j) if (!usedB[j]) r.unresolvedB.push_back(j);
    return r;
}

}  // namespace mg::midi
