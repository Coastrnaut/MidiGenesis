#include "midigenesis/core/validate.h"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <sstream>
#include <string_view>
#include <utility>

namespace mg {

bool hasErrors(const std::vector<Diagnostic>& d) {
    return std::any_of(d.begin(), d.end(), [](const Diagnostic& x) { return x.severity == Severity::Error; });
}

std::string formatDiagnostics(const std::vector<Diagnostic>& d) {
    std::ostringstream os;
    for (const auto& x : d) {
        os << (x.severity == Severity::Error ? "error" : x.severity == Severity::Warning ? "warning" : "info") << " [" << x.code << "] " << x.message;
        if (x.trackId) os << " (track " << x.trackId << ")";
        if (x.tick >= 0) os << " @tick " << x.tick;
        os << "\n";
    }
    return os.str();
}

static bool isDrumRole(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

namespace {
// MG-551 follow-up (1M-note songs): true when every track and note id is non-zero and unique. Then the id tree below is
// never needed (every insert would succeed), so the diagnostics are identical without it; otherwise the original
// in-order checks run unchanged and report exactly what they reported before.
bool idsUniqueAndNonZero(const Composition& c) {
    std::vector<StableId> all;
    std::size_t n = c.tracks.size();
    for (const auto& t : c.tracks) n += t.notes.size();
    all.reserve(n);
    for (const auto& t : c.tracks) {
        if (t.id == 0) return false;
        all.push_back(t.id);
        for (const auto& note : t.notes) {
            if (note.id == 0) return false;
            all.push_back(note.id);
        }
    }
    std::sort(all.begin(), all.end());
    return std::adjacent_find(all.begin(), all.end()) == all.end();
}

// Last note end per pitch of one track: a flat table for MIDI pitches with a map for out-of-range pitches (those are
// reported as invalid and still take part in the overlap check, as before). Same values as std::map<int, Tick>.
class LastEnds {
public:
    const Tick* find(int pitch) const {
        if (pitch >= 0 && pitch < 128) return seen_[std::size_t(pitch)] ? &end_[std::size_t(pitch)] : nullptr;
        auto it = other_.find(pitch);
        return it == other_.end() ? nullptr : &it->second;
    }
    void raise(int pitch, Tick end) {  // map[pitch] = max(map[pitch], end), a missing entry counting as 0
        if (pitch >= 0 && pitch < 128) {
            Tick& v = end_[std::size_t(pitch)];
            v = std::max(seen_[std::size_t(pitch)] ? v : Tick(0), end);
            seen_[std::size_t(pitch)] = true;
            return;
        }
        Tick& v = other_[pitch];
        v = std::max(v, end);
    }

private:
    std::array<Tick, 128> end_{};
    std::array<bool, 128> seen_{};
    std::map<int, Tick> other_;
};
// MG-4163: two tracks on one channel that hold the same key at once. In a MIDI file the first note-off on that channel and
// key ends both notes. Channel 10 is left out (General MIDI drum sounds ignore note-off), and so are muted tracks. One
// warning per note, naming its own track and the first other track (song order) whose note of that key still sounds;
// always a warning, so that no song that passes today fails. Overlaps inside one track stay with score.overlap.
std::string keyName(int pitch) {
    static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (pitch < 0 || pitch > 127) return std::to_string(pitch);
    return std::string(names[pitch % 12]) + std::to_string(pitch / 12 - 1);
}

void overlapsAcrossTracks(const Composition& c, std::vector<Diagnostic>& out) {
    struct Heard { Tick start; std::size_t track; const Note* note; };
    // MG-4163: one channel of one port. A part keeps the port it came from while its channel is the one it came from
    // (MG-3582 replays that route at export); every other part is on the first port. Notes on two ports never meet.
    std::map<std::pair<int, int>, std::vector<Heard>> byChannel;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        if (t.muted || t.channel == kPercussionChannel) continue;
        const int port = t.sourcePort >= 0 && t.sourceChannel == t.channel ? t.sourcePort : 0;
        for (const auto& n : t.notes) byChannel[{port, t.channel}].push_back({n.start, ti, &n});
    }
    for (auto& [route, notes] : byChannel) {
        const auto [port, channel] = route;
        std::stable_sort(notes.begin(), notes.end(), [](const Heard& a, const Heard& b) { return a.start != b.start ? a.start < b.start : a.track < b.track; });
        std::map<int, std::map<std::size_t, Tick>> lastEnd;  // key -> track -> last end
        for (const Heard& h : notes) {
            auto& ends = lastEnd[h.note->pitch];
            for (const auto& [other, end] : ends) {
                if (other == h.track || end <= h.start) continue;
                out.push_back({Severity::Warning, "score.overlap_across_tracks",
                               "same key " + keyName(h.note->pitch) + " on channel " + std::to_string(channel + 1) +
                                   (port > 0 ? " of port " + std::to_string(port + 1) : std::string()) + " sounds in tracks '" +
                                   c.tracks[other].name + "' and '" + c.tracks[h.track].name + "' at once; the first note-off ends both",
                               c.tracks[h.track].id, h.note->id, h.start});
                break;
            }
            Tick& mine = ends[h.track];
            mine = std::max(mine, h.note->end());
        }
    }
}
}  // namespace

std::vector<Diagnostic> validateComposition(const Composition& c, const ValidationOptions& opt) {
    std::vector<Diagnostic> out;
    // MG-551 follow-up: with errorsOnly, warnings and notes are not built at all (a 1M-note song can carry hundreds of
    // thousands of overlap warnings); the errors are exactly those of a full run, in the same order.
    auto add = [&](Severity s, std::string_view code, std::string_view msg, StableId tr = 0, StableId nid = 0, Tick t = -1) {
        if (opt.errorsOnly && s != Severity::Error) return;
        out.push_back({s, std::string(code), std::string(msg), tr, nid, t});
    };
    if (auto st = c.timeMap.validate(); !st) add(Severity::Error, st.error().code, st.error().message);
    if (c.key.tonic < 0 || c.key.tonic > 11) add(Severity::Error, "score.key", "key tonic out of range");
    std::size_t events = 0;
    const bool idsClean = idsUniqueAndNonZero(c);
    std::set<StableId> ids;
    std::map<int, int> channelUse;
    for (const auto& t : c.tracks) {
        if (!idsClean && (!ids.insert(t.id).second || t.id == 0)) add(Severity::Error, "score.duplicate_id", "track id duplicated or zero", t.id);
        if (t.channel < 0 || t.channel > 15) add(Severity::Error, "score.invalid_channel", "channel outside 0..15", t.id);
        if (t.program < 0 || t.program > 127) add(Severity::Error, "score.invalid_program", "program outside 0..127", t.id);
        if (opt.requirePercussionChannel && isDrumRole(t.role) && t.channel != kPercussionChannel)
            add(Severity::Error, "score.drum_channel", "drum track must use GM percussion channel 10 (index 9)", t.id);
        if (!isDrumRole(t.role) && t.channel == kPercussionChannel && !t.notes.empty())
            add(Severity::Warning, "score.melodic_on_drum_channel", "melodic track on percussion channel", t.id);
        channelUse[t.channel]++;
        events += t.notes.size() * 2 + t.controls.size();
        LastEnds lastEndByPitch;
        std::vector<const Note*> sorted;
        sorted.reserve(t.notes.size());
        for (const auto& n : t.notes) sorted.push_back(&n);
        std::stable_sort(sorted.begin(), sorted.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
        for (const Note* n : sorted) {
            if (!idsClean && (!ids.insert(n->id).second || n->id == 0)) add(Severity::Error, "score.duplicate_id", "note id duplicated or zero", t.id, n->id, n->start);
            if (n->pitch < 0 || n->pitch > 127) add(Severity::Error, "score.invalid_pitch", "pitch outside 0..127", t.id, n->id, n->start);
            if (n->velocity < 1 || n->velocity > 127) add(Severity::Error, "score.invalid_velocity", "velocity outside 1..127", t.id, n->id, n->start);
            if (n->releaseVelocity < 0 || n->releaseVelocity > 127)  // MG-3556: 0 = none
                add(Severity::Error, "score.invalid_velocity", "release velocity outside 0..127", t.id, n->id, n->start);
            if (n->start < 0) add(Severity::Error, "score.negative_time", "note starts before tick 0", t.id, n->id, n->start);
            if (n->duration <= 0) add(Severity::Error, "score.invalid_duration", "non-positive duration (hanging or zero note)", t.id, n->id, n->start);
            if (n->duration > opt.maxDuration) add(Severity::Error, "score.extreme_duration", "duration exceeds limit (hanging note)", t.id, n->id, n->start);
            const Tick* last = lastEndByPitch.find(n->pitch);
            if (last && n->start < *last) {
                Severity s = opt.overlap == OverlapPolicy::Reject ? Severity::Error : Severity::Warning;
                add(s, "score.overlap", "same-pitch overlap (collision)", t.id, n->id, n->start);
            }
            lastEndByPitch.raise(n->pitch, n->end());
        }
        for (const auto& ce : t.controls) {
            if (ce.tick < 0) add(Severity::Error, "score.negative_time", "control before tick 0", t.id, 0, ce.tick);
            bool bad = false;
            switch (ce.type) {
                case ControlType::ProgramChange: bad = ce.a < 0 || ce.a > 127; break;
                case ControlType::ControlChange: bad = ce.a < 0 || ce.a > 127 || ce.b < 0 || ce.b > 127; break;
                case ControlType::PitchBend: bad = ce.b < -8192 || ce.b > 8191; break;
                case ControlType::ChannelPressure: bad = ce.b < 0 || ce.b > 127; break;
                case ControlType::PolyPressure: bad = ce.a < 0 || ce.a > 127 || ce.b < 0 || ce.b > 127; break;
            }
            if (bad) add(Severity::Error, "score.invalid_control", "controller value out of range", t.id, 0, ce.tick);
        }
    }
    if (!opt.errorsOnly) overlapsAcrossTracks(c, out);
    if (events > opt.maxEvents) add(Severity::Error, "score.too_many_events", "event count " + std::to_string(events) + " exceeds the limit of " + std::to_string(opt.maxEvents) + " events");  // MG-1607
    for (const auto& [ch, n] : channelUse)
        if (ch != kPercussionChannel && n > opt.maxTracksPerChannel)
            add(Severity::Warning, "score.channel_collision", "channel " + std::to_string(ch) + " shared by " + std::to_string(n) + " tracks");
    for (const auto& s : c.sections)
        if (s.bars <= 0) add(Severity::Error, "score.empty_section", "section '" + s.label + "' has no bars");
    for (std::size_t i = 1; i < c.sections.size(); ++i)
        if (c.sections[i].startBar < c.sections[i - 1].startBar + c.sections[i - 1].bars)
            add(Severity::Error, "score.section_overlap", "sections overlap: " + c.sections[i - 1].label + " / " + c.sections[i].label);
    return out;
}

Status applyOverlapPolicy(Track& t, OverlapPolicy p) {
    if (p == OverlapPolicy::Allow) return okStatus();
    t.sortEvents();
    std::map<int, Note*> last;
    for (auto& n : t.notes) {
        auto it = last.find(n.pitch);
        if (it != last.end() && n.start < it->second->end()) {
            if (p == OverlapPolicy::Reject) return Status::fail("score.overlap", "same-pitch overlap at tick " + std::to_string(n.start));
            Tick d = n.start - it->second->start;
            if (d <= 0) return Status::fail("score.overlap", "identical-onset duplicate notes cannot be truncated");
            it->second->duration = d;
        }
        last[n.pitch] = &n;
    }
    return okStatus();
}

Status assignChannels(Composition& c) {
    std::vector<int> free;
    for (int ch = 0; ch < 16; ++ch)
        if (ch != kPercussionChannel) free.push_back(ch);
    std::size_t next = 0;
    for (auto& t : c.tracks) {
        if (isDrumRole(t.role)) { t.channel = kPercussionChannel; continue; }
        if (next >= free.size())
            return Status::fail("score.channels_exhausted", "more than 15 melodic tracks: MIDI channels exhausted; merge tracks or export per-track files");
        t.channel = free[next++];
    }
    return okStatus();
}

}  // namespace mg
