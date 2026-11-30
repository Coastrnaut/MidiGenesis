#include "midigenesis/core/validate.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>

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

std::vector<Diagnostic> validateComposition(const Composition& c, const ValidationOptions& opt) {
    std::vector<Diagnostic> out;
    auto add = [&](Severity s, std::string code, std::string msg, StableId tr = 0, StableId nid = 0, Tick t = -1) {
        out.push_back({s, std::move(code), std::move(msg), tr, nid, t});
    };
    if (auto st = c.timeMap.validate(); !st) add(Severity::Error, st.error().code, st.error().message);
    if (c.key.tonic < 0 || c.key.tonic > 11) add(Severity::Error, "score.key", "key tonic out of range");
    std::size_t events = 0;
    std::set<StableId> ids;
    std::map<int, int> channelUse;
    for (const auto& t : c.tracks) {
        if (!ids.insert(t.id).second || t.id == 0) add(Severity::Error, "score.duplicate_id", "track id duplicated or zero", t.id);
        if (t.channel < 0 || t.channel > 15) add(Severity::Error, "score.invalid_channel", "channel outside 0..15", t.id);
        if (t.program < 0 || t.program > 127) add(Severity::Error, "score.invalid_program", "program outside 0..127", t.id);
        if (opt.requirePercussionChannel && isDrumRole(t.role) && t.channel != kPercussionChannel)
            add(Severity::Error, "score.drum_channel", "drum track must use GM percussion channel 10 (index 9)", t.id);
        if (!isDrumRole(t.role) && t.channel == kPercussionChannel && !t.notes.empty())
            add(Severity::Warning, "score.melodic_on_drum_channel", "melodic track on percussion channel", t.id);
        channelUse[t.channel]++;
        events += t.notes.size() * 2 + t.controls.size();
        std::map<int, Tick> lastEndByPitch;
        std::vector<const Note*> sorted;
        for (const auto& n : t.notes) sorted.push_back(&n);
        std::stable_sort(sorted.begin(), sorted.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
        for (const Note* n : sorted) {
            if (!ids.insert(n->id).second || n->id == 0) add(Severity::Error, "score.duplicate_id", "note id duplicated or zero", t.id, n->id, n->start);
            if (n->pitch < 0 || n->pitch > 127) add(Severity::Error, "score.invalid_pitch", "pitch outside 0..127", t.id, n->id, n->start);
            if (n->velocity < 1 || n->velocity > 127) add(Severity::Error, "score.invalid_velocity", "velocity outside 1..127", t.id, n->id, n->start);
            if (n->start < 0) add(Severity::Error, "score.negative_time", "note starts before tick 0", t.id, n->id, n->start);
            if (n->duration <= 0) add(Severity::Error, "score.invalid_duration", "non-positive duration (hanging or zero note)", t.id, n->id, n->start);
            if (n->duration > opt.maxDuration) add(Severity::Error, "score.extreme_duration", "duration exceeds limit (hanging note)", t.id, n->id, n->start);
            auto it = lastEndByPitch.find(n->pitch);
            if (it != lastEndByPitch.end() && n->start < it->second) {
                Severity s = opt.overlap == OverlapPolicy::Reject ? Severity::Error : Severity::Warning;
                add(s, "score.overlap", "same-pitch overlap (collision)", t.id, n->id, n->start);
            }
            lastEndByPitch[n->pitch] = std::max(lastEndByPitch[n->pitch], n->end());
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
    if (events > opt.maxEvents) add(Severity::Error, "score.too_many_events", "event count " + std::to_string(events) + " exceeds limit");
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
